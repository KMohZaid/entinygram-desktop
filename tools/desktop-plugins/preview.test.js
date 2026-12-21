import { expect, test } from "bun:test";
import { loadPackage, packTypeScript, preview } from "./preview.mjs";
import example from "./preview.example.json";

const pack = (source, index = 6) => Buffer.from(JSON.stringify(example.with(index, source)));

test("manifest is a closed Desktop contract", () => {
  for (const [index, value] of ["android", "arm64", "python", "../x", "1.01.0", "chat.read", ""].entries()) {
    expect(() => loadPackage(pack(value, index))).toThrow();
  }
  expect(() => loadPackage(pack("exteragram-python311", 2))).toThrow("Python worker unavailable");
  for (const bytes of [Buffer.from([255]), Buffer.alloc(65537), pack("\ud800"), pack("\0"),
    Buffer.from(JSON.stringify([...example, "extra"])), Buffer.from("\ufeff" + JSON.stringify(example))]) {
    expect(() => loadPackage(bytes)).toThrow();
  }
});

test("QuickJS takes literal text and exposes no host bindings", () => {
  const text = 'a"); throw 1; // 💬';
  expect(preview(pack(example[6]), text)).toBe(text.toUpperCase());
  expect(preview(pack("function preview(){return [typeof process,typeof Bun,typeof fetch,typeof require,typeof std,typeof os].join()}"), ""))
    .toBe(Array(6).fill("undefined").join());
});

test("fail closed on invalid inputs, exceptions, async and excessive output", () => {
  expect(() => preview(pack(example[6]), "a".repeat(8193))).toThrow();
  for (const body of ["throw 1", "return 42", "return Promise.resolve('x')", "return 'a'.repeat(8193)", "return '€'.repeat(3000)"]) {
    expect(() => preview(pack("function preview(){" + body + "}"), "")).toThrow();
  }
});

test("deadline stops a busy worker", () => {
  expect(() => preview(pack("while(true){}"), "")).toThrow("Preview failed");
}, 5000);

test("TypeScript is erased before packaging", () => {
  const bytes = packTypeScript("example.upper", "1.0.0",
    "function preview(text: string): string { return text.toUpperCase() }");
  expect(preview(bytes, "test")).toBe("TEST");
});
