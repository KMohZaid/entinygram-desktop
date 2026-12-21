use plugin_analyzer::{analyze, Report, Severity, RULESET_VERSION};
use std::{
    fs,
    io::{Cursor, Write},
    process::Command,
};

fn has(r: &Report, id: &str, severity: Severity) {
    assert!(r.is_consistent());
    assert!(
        r.findings
            .iter()
            .any(|f| f.rule == id && f.severity == severity),
        "{id}: {:?}",
        r.findings
    );
}

fn package(source: &str) -> Vec<u8> {
    serde_json::to_vec(&[
        "entinygram.desktop.script.v1",
        "windows-x64",
        "inugram-quickjs",
        "example.test",
        "1.0.0",
        "text.preview",
        source,
    ])
    .unwrap()
}

#[test]
fn package_scans_decoded_source_and_binds_original_bytes() {
    let bytes = package("function preview(t) {\n return eval(t); }");
    let report = analyze("x.json", &bytes);
    has(&report, "dynamic-code", Severity::Danger);
    assert_eq!(report.ruleset_version, "1.1.0-desktop.1");
    assert_eq!(report.artifacts[0].size, bytes.len());
    assert_eq!(report.findings[0].artifact, "root.json/source.js");
    assert_eq!(report.findings[0].location.line, 2);
    assert_ne!(
        report.sha256,
        analyze("x.json", &[bytes.as_slice(), b" "].concat()).sha256
    );
    for bad in [
        b"[]".to_vec(),
        package(""),
        package("\0"),
        package(&"a".repeat(65536)),
    ] {
        assert!(!analyze("x.json", &bad).traversal_complete);
    }
}

#[test]
fn synthetic_capabilities() {
    use Severity::{Caution, Danger};
    for (file, source, id, level) in [
        (
            "x.plugin",
            "import subprocess\nsubprocess.run(cmd)",
            "process-exec",
            Danger,
        ),
        ("x.py", "open('file')", "file-access", Caution),
        ("x.inu.js", "fetch(x)", "network", Caution),
        ("x.js", "new Function(x)", "dynamic-code", Danger),
        ("x.js", "import(x)", "desktop-import", Danger),
        (
            "x.js",
            "require('node:child_process')",
            "desktop-process",
            Danger,
        ),
        ("x.js", "fs.readFileSync(x)", "desktop-filesystem", Caution),
        ("x.js", "require('node:https')", "desktop-network", Caution),
        (
            "x.js",
            "'https://me:pw@example.invalid'",
            "desktop-url",
            Danger,
        ),
        (
            "x.js",
            r"'\x41\x42\x43\x44\x45\x46\x47\x48'",
            "desktop-obfuscation",
            Danger,
        ),
    ] {
        has(&analyze(file, source.as_bytes()), id, level);
    }
    has(
        &analyze("x.js", format!("'{}'", "A".repeat(4096)).as_bytes()),
        "desktop-blob",
        Caution,
    );
}

#[test]
fn zip_paths_and_nested_source() {
    for name in [
        "../x.js",
        r"..\x.js",
        "C:/x.js",
        "/x.js",
        "ok.js:stream",
        "ok/x.js",
        "ok/package.json",
    ] {
        let mut zip = zip::ZipWriter::new(Cursor::new(Vec::new()));
        zip.start_file(name, zip::write::SimpleFileOptions::default())
            .unwrap();
        if name.ends_with(".json") {
            zip.write_all(&package("eval(x)")).unwrap();
        } else {
            zip.write_all(b"eval(x)").unwrap();
        }
        let r = analyze("x.zip", &zip.finish().unwrap().into_inner());
        has(
            &r,
            if name.starts_with("ok/") {
                "dynamic-code"
            } else {
                "desktop-archive-path"
            },
            Severity::Danger,
        );
    }
}

#[test]
fn cli_sorted_deterministic_and_static() {
    let dir = std::env::temp_dir().join(format!("desktop-scanner-{}", std::process::id()));
    fs::create_dir(&dir).unwrap();
    let scan = |name: &str, json: bool| {
        let mut cmd = Command::new(env!("CARGO_BIN_EXE_plugin-analyzer"));
        cmd.current_dir(&dir).args(["scan", name]);
        if json {
            cmd.arg("--json");
        }
        cmd.output().unwrap()
    };
    fs::write(dir.join("b.py"), "open('marker','w')\neval(x)").unwrap();
    fs::write(dir.join("a.js"), "function preview(t) { return t; }").unwrap();
    assert_eq!(scan("a.js", true).status.code(), Some(2));
    fs::write(dir.join("a.js"), "const value = 42;").unwrap();
    assert!(scan("a.js", false).status.success());
    let result = scan(".", true);
    assert_eq!(result.status.code(), Some(1));
    assert_eq!(result.stdout, scan(".", true).stdout);
    let rows: serde_json::Value = serde_json::from_slice(&result.stdout).unwrap();
    assert_eq!(rows[0]["report"]["ruleset_version"], RULESET_VERSION);
    assert_eq!(rows[0]["report"]["risk_level"], "none");
    assert_eq!(rows[1]["report"]["risk_level"], "high");
    assert!(String::from_utf8(scan("b.py", false).stdout)
        .unwrap()
        .contains("dynamic-code"));
    assert!(!dir.join("marker").exists());
    fs::write(dir.join("bad.json"), "[]").unwrap();
    assert_eq!(scan("bad.json", true).status.code(), Some(2));
    fs::remove_file(dir.join("a.js")).unwrap();
    fs::remove_file(dir.join("b.py")).unwrap();
    fs::remove_file(dir.join("bad.json")).unwrap();
    fs::remove_dir(dir).unwrap();
}
