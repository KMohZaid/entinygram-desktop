import { spawnSync } from "node:child_process";
import { fileURLToPath } from "node:url";

const validText = text => typeof text === "string" && text.isWellFormed()
  && !text.includes("\0") && Buffer.byteLength(text) <= 8192;

export function loadPackage(bytes) {
  if (!(bytes instanceof Uint8Array) || bytes.length > 65536) throw Error("Invalid package");
  const record = JSON.parse(new TextDecoder("utf8", { fatal: true, ignoreBOM: true }).decode(bytes));
  if (!Array.isArray(record) || record.length !== 7
    || !record.every(value => typeof value === "string" && value.isWellFormed())) {
    throw Error("Invalid manifest");
  }
  const [format, platform, engine, id, version, grant, source] = record;
  if (format !== "entinygram.desktop.script.v1" || platform !== "windows-x64"
    || id.length > 80 || !/^[a-z][a-z0-9]*(?:[.-][a-z0-9]+)*$/.test(id)
    || !/^(?:0|[1-9][0-9]{0,5})(?:\.(?:0|[1-9][0-9]{0,5})){2}$/.test(version)
    || grant !== "text.preview" || !source.length || source.includes("\0")) {
    throw Error("Invalid manifest");
  }
  if (engine === "exteragram-python311") throw Error("Python worker unavailable");
  if (engine !== "inugram-quickjs") throw Error("Unknown engine");
  return { id, version, source };
}

export function preview(bytes, text) {
  const { source } = loadPackage(bytes);
  if (!validText(text)) throw Error("Invalid input");
  const worker = fileURLToPath(new URL("./quickjs-worker.mjs", import.meta.url));
  const result = spawnSync(process.execPath, [worker], {
    input: JSON.stringify([source, text]), encoding: "utf8", timeout: 2000,
    killSignal: "SIGKILL", windowsHide: true, maxBuffer: 65536,
  });
  if (result.error || result.status !== 0) throw Error("Preview failed");
  const output = JSON.parse(result.stdout);
  if (!validText(output)) throw Error("Invalid output");
  return output;
}

export function packTypeScript(id, version, source) {
  if (typeof source !== "string" || !source.isWellFormed() || Buffer.byteLength(source) > 65536) {
    throw Error("Invalid TypeScript");
  }
  const compiler = new Bun.Transpiler({ loader: "ts" });
  const js = compiler.transformSync(source);
  const bytes = Buffer.from(JSON.stringify([
    "entinygram.desktop.script.v1", "windows-x64", "inugram-quickjs",
    id, version, "text.preview", js,
  ]));
  loadPackage(bytes);
  return bytes;
}
