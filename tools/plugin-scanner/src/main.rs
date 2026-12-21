use plugin_analyzer::{analyze, Engine, Report, RiskLevel, MAX_BYTES};
use std::{
    env, fs,
    io::{self, Read},
    path::{Path, PathBuf},
    process::ExitCode,
};

fn collect(
    path: &Path,
    depth: usize,
    files: &mut Vec<PathBuf>,
    remaining: &mut usize,
) -> io::Result<()> {
    if depth > 32 || *remaining == 0 {
        return Err(io::Error::other("directory limit exceeded"));
    }
    *remaining -= 1;
    let meta = path.symlink_metadata()?;
    #[cfg(windows)]
    {
        use std::os::windows::fs::MetadataExt;
        if meta.file_attributes() & 0x400 != 0 {
            return Err(io::Error::other("reparse point rejected"));
        }
    }
    if meta.is_dir() {
        let mut entries = Vec::new();
        for entry in fs::read_dir(path)? {
            if entries.len() >= *remaining {
                return Err(io::Error::other("directory limit exceeded"));
            }
            entries.push(entry?.path());
        }
        entries.sort();
        for child in entries {
            collect(&child, depth + 1, files, remaining)?;
        }
    } else if !meta.is_file() {
        return Err(io::Error::other("expected a regular file"));
    } else {
        let name = path.to_string_lossy().to_ascii_lowercase();
        if Engine::from_filename(&name).is_some()
            || name.ends_with(".json")
            || name.ends_with(".zip")
        {
            files.push(path.to_owned());
        }
    }
    Ok(())
}

fn show(path: &Path, report: &Report) {
    println!(
        "{path:?}  {}  {:?}  {:?}",
        report.ruleset_version, report.risk_level, report.decision
    );
    for f in &report.findings {
        println!(
            "  {:?}:{}:{} {:?} {}  {:?}",
            f.artifact, f.location.line, f.location.column, f.severity, f.rule, f.message
        );
    }
    for limit in &report.limits {
        println!("  incomplete: {limit:?}");
    }
}

fn run() -> io::Result<ExitCode> {
    let mut args = env::args_os().skip(1);
    let usage = || io::Error::other("usage: plugin-analyzer scan <file-or-dir> [--json]");
    if args.next().as_deref() != Some("scan".as_ref()) {
        return Err(usage());
    }
    let mut json = false;
    let mut input = None;
    for arg in args {
        if arg == "--json" && !json {
            json = true;
        } else if arg.to_string_lossy().starts_with('-')
            || input.replace(PathBuf::from(arg)).is_some()
        {
            return Err(usage());
        }
    }
    let root = input.ok_or_else(usage)?;
    #[cfg(windows)]
    if root
        .to_string_lossy()
        .replace('/', "\\")
        .starts_with("\\\\")
    {
        return Err(io::Error::other("use a local path"));
    }
    let mut files = Vec::new();
    collect(&root, 0, &mut files, &mut 4096)?;
    if files.is_empty() {
        return Err(io::Error::other("no supported plugin files"));
    }
    let mut status = 0;
    if json {
        print!("[");
    }
    for (i, file) in files.iter().enumerate() {
        let mut bytes = Vec::new();
        if let Err(err) = fs::File::open(file)
            .and_then(|input| input.take(MAX_BYTES as u64 + 1).read_to_end(&mut bytes))
        {
            if status == 0 {
                status = 2;
            }
            if json {
                if i > 0 {
                    print!(",");
                }
                serde_json::to_writer(
                    io::stdout(),
                    &serde_json::json!({
                        "path": file.to_string_lossy(), "error": "read_failed"
                    }),
                )?;
            } else {
                eprintln!("{file:?}: {err}");
            }
            continue;
        }
        let report = analyze(&file.to_string_lossy(), &bytes);
        if report.risk_level >= RiskLevel::High {
            status = 1;
        } else if !report.traversal_complete && status == 0 {
            status = 2;
        }
        if json {
            if i > 0 {
                print!(",");
            }
            serde_json::to_writer(
                io::stdout(),
                &serde_json::json!({"path": file.to_string_lossy(), "report": report}),
            )?;
        } else {
            show(file, &report);
        }
    }
    if json {
        println!("]");
    }
    Ok(ExitCode::from(status))
}

fn main() -> ExitCode {
    run().unwrap_or_else(|err| {
        eprintln!("{err}");
        ExitCode::from(2)
    })
}
