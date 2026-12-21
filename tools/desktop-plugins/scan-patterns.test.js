import { expect, test } from "bun:test";

const cpp = await Bun.file(new URL("../../src/fork/plugins/entiny_plugins.cpp", import.meta.url)).text();
const checks = new Map();
for (const [, pattern, key, high] of cpp.matchAll(
  /check\(uR"re\((.+)\)re"_q,\s*tr::lng_entiny_plugins_(\w+)\(tr::now\), (true|false)\);/g,
)) {
  checks.set(key, {
    pattern: new RegExp(pattern.replace(/^\(\?i\)/, ""), pattern.startsWith("(?i)") ? "i" : ""),
    high: high === "true",
  });
}

test("import patterns match synthetic source and classify consent", () => {
  const cases = [
    ["code", true, "eval(x)", "new Function(x)", "import(x)", "require(x)"],
    ["process", true, "Bun.spawn(cmd)", "node:child_process"],
    ["url", true, "HTTP://example.invalid", "https://user@example.invalid"],
    ["hidden", true, "\\x41".repeat(8)],
    ["network", false, "fetch(x)", "new WebSocket(x)"],
    ["files", false, "fs.readFile(x)", "import fs from 'node:fs'"],
    ["blob", false, "A".repeat(4096)],
  ];
  expect(checks.size).toBe(cases.length);
  for (const [key, high, ...sources] of cases) {
    const check = checks.get(key);
    expect(check.high).toBe(high);
    for (const source of sources) expect(check.pattern.test(source)).toBe(true);
    expect(check.pattern.test("function preview(t) { return t.toUpperCase(); }")).toBe(false);
  }
});
