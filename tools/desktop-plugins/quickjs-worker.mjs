import { readFileSync } from "node:fs";
import create from "../../worktree/Telegram/ThirdParty/widget-sandbox/packages/quickjs-wasm/dist/emscripten-module.mjs";
import { QuickJSFFI } from "../../worktree/Telegram/ThirdParty/widget-sandbox/packages/quickjs-wasm/dist/ffi.mjs";

const [source, text] = JSON.parse(readFileSync(0, "utf8"));
const wasm = new URL("../../worktree/Telegram/ThirdParty/widget-sandbox/packages/quickjs-wasm/dist/emscripten-module.wasm", import.meta.url);
const module = await create({ wasmBinary: readFileSync(wasm) });
const api = new QuickJSFFI(module);
const runtime = api.QTS_NewRuntime();
api.QTS_RuntimeSetMemoryLimit(runtime, 8 * 1024 * 1024);
api.QTS_RuntimeSetMaxStackSize(runtime, 256 * 1024);
const context = api.QTS_NewContext(runtime, 0);
if (!context) process.exit(1);

function evaluate(code) {
  const length = module.lengthBytesUTF8(code);
  const pointer = module._malloc(length + 1);
  if (!pointer) process.exit(1);
  module.stringToUTF8(code, pointer, length + 1);
  const value = api.QTS_Eval(context, pointer, length, "preview.js", 0, 0);
  module._free(pointer);
  if (!value || api.QTS_ResolveException(context, value)) process.exit(1);
  return value;
}

api.QTS_FreeValuePointer(context, evaluate("const encodeResult = JSON.stringify;"));
api.QTS_FreeValuePointer(context, evaluate(source));
const result = evaluate(`((value) => typeof value === "string" && value.length <= 8192
  ? encodeResult(value) : "null")(preview(${JSON.stringify(text)}))`);
const output = api.QTS_GetString(context, result);
if (!output) process.exit(1);
process.stdout.write(module.UTF8ToString(output));
