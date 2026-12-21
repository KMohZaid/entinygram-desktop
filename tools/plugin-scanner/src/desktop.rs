use crate::*;
use regex::Regex;
use std::sync::LazyLock;

pub(crate) fn package(
    bytes: &[u8],
    path: &str,
    r: &mut Report,
    scan: impl FnOnce(&[u8], &mut Report),
) {
    r.artifacts.push(Artifact {
        path: path.into(),
        format: "desktop-json".into(),
        sha256: r.sha256.clone(),
        size: bytes.len(),
    });
    if bytes.len() > 65536 {
        r.limit("desktop_package_size");
        return;
    }
    let Ok([format, target, runtime, id, version, grant, source]) =
        serde_json::from_slice::<[String; 7]>(bytes)
    else {
        r.limit("invalid_desktop_package");
        return;
    };
    static ID: LazyLock<Regex> =
        LazyLock::new(|| Regex::new(r"^[a-z][a-z0-9]*(?:[.-][a-z0-9]+)*$").unwrap());
    static VERSION: LazyLock<Regex> =
        LazyLock::new(|| Regex::new(r"^(0|[1-9][0-9]{0,5})(\.(0|[1-9][0-9]{0,5})){2}$").unwrap());
    if format != "entinygram.desktop.script.v1"
        || target != "windows-x64"
        || runtime != "inugram-quickjs"
        || id.len() > 80
        || !ID.is_match(&id)
        || !VERSION.is_match(&version)
        || grant != "text.preview"
        || source.is_empty()
        || source.contains('\0')
    {
        r.limit("invalid_desktop_package");
        return;
    }
    if r.artifacts.len() == 1 {
        r.engine = Some(Engine::Inu);
    }
    scan(source.as_bytes(), r);
}

pub(crate) fn unsafe_path(name: &str) -> bool {
    name.starts_with(['/', '\\'])
        || name.contains([':', '\0'])
        || name.split(['/', '\\']).any(|p| p.ends_with(['.', ' ']))
}

fn finding(
    rule: &str,
    severity: Severity,
    message: &str,
    path: &str,
    location: Location,
) -> Finding {
    Finding {
        rule: rule.into(),
        severity,
        confidence: Confidence::Heuristic,
        category: "desktop".into(),
        symbol: rule.into(),
        message: message.into(),
        location,
        origins: vec![],
        artifact: path.into(),
    }
}

pub(crate) fn archive_issue(path: &str, index: usize, r: &mut Report) {
    r.add(finding(
        "desktop-archive-path",
        Severity::Danger,
        &format!("Unsafe ZIP entry #{index}"),
        path,
        Location {
            line: 1,
            column: 1,
            byte_start: 0,
            byte_end: 0,
        },
    ));
}

pub(crate) fn source(engine: Engine, s: &str, path: &str, r: &mut Report) {
    use Severity::{Caution, Danger};
    static RULES: LazyLock<Vec<(&str, Severity, &str, Regex)>> = LazyLock::new(|| {
        [
        ("desktop-process", Danger, "Process or shell access", r"\b(child_process|spawnSync|execSync|execFile|Deno\.Command|Bun\.spawn|WScript\.Shell|os\.startfile|ShellExecuteW?|CreateProcessW?)\b"),
        ("desktop-filesystem", Caution, "Filesystem access", r#"['"](?:node:)?fs(?:/promises)?['"]|\b(fs|Deno|Bun)\s*\.\s*(?:promises|file|write|read|open|remove|unlink|mkdir)\w*"#),
        ("desktop-network", Caution, "Network module", r#"['"](?:node:)?(?:https?|net|tls|dgram|dns|axios|undici)['"]|\b(?:https?|net|axios)\.(?:get|post|connect|request)\s*\("#),
        ("desktop-import", Danger, "Dynamic module loading", r"\b(import|require|__import__|importlib\.import_module)\s*\("),
        ("desktop-url", Danger, "Cleartext, credential-bearing or webhook URL", r#"(?i)\b(?:http|ws)://|(?:https|wss)://(?:[^\s/'"<>@]+@|(?:discord(?:app)?\.com/api/webhooks|api\.telegram\.org/bot|webhook\.site/))"#),
        ("desktop-obfuscation", Danger, "Repeated escaped characters", r"(?:\\(?:x[0-9a-fA-F]{2}|u[0-9a-fA-F]{4})){8,}"),
        ("desktop-blob", Caution, "Large encoded literal", r"[A-Za-z0-9+/_-]+"),
    ].into_iter().map(|(id, sev, msg, re)| (id, sev, msg, Regex::new(re).unwrap())).collect()
    });
    for (id, severity, message, re) in RULES.iter() {
        if engine == Engine::Extera && matches!(*id, "desktop-filesystem" | "desktop-network") {
            continue;
        }
        if let Some(m) = re
            .find_iter(s)
            .find(|m| *id != "desktop-blob" || m.len() >= 4096)
        {
            let prefix = &s[..m.start()];
            r.add(finding(
                id,
                *severity,
                message,
                path,
                Location {
                    line: prefix.bytes().filter(|&b| b == b'\n').count() + 1,
                    column: prefix.rsplit('\n').next().unwrap().len() + 1,
                    byte_start: m.start(),
                    byte_end: m.end(),
                },
            ));
        }
    }
}
