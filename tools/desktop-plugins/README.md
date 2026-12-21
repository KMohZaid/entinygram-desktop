# Desktop plugin tools

The glossary and metadata checks use Node.js and standard input only. They do not
install anything, execute plugin code, contact a server or verify authorship.

## Glossary package v1

Start with [glossary.example.json](./glossary.example.json), a six-rule English
to Ukrainian example. The package cannot read chats, select a translator or
choose a target language. Its substitutions apply literally, so check that they
suit the language you intend to translate into.

### Import in Desktop

The source includes this flow, not yet verified in a running build:

1. Open **Settings > entinyGram > AI and translator > Translator > Glossary plugin**.
2. Select **Choose JSON**, then a local package such as the example above.
   Check the displayed name, ID, version and every rule. These labels are
   supplied by the author, not proof of identity.
3. **Apply** replaces the current account's imported rules. **Cancel** leaves
   them unchanged. Personal rules are separate and win on an identical source.
   Import does not turn on **Translation glossary**; use that switch on the
   Translator page to enable or suspend the rules for outgoing translation.
4. To clear imported rules only, reopen **Glossary plugin**, select **Remove**
   and confirm. Keep the original JSON if you may need to reimport it.

### Inspect a package without Desktop

From the repository root in PowerShell 7:

```powershell
Get-Content -Raw -Encoding utf8 .\tools\desktop-plugins\glossary.example.json | node tools/desktop-plugins/glossary.mjs
Get-Content -Raw -Encoding utf8 .\tools\desktop-plugins\glossary.example.json | node tools/desktop-plugins/glossary.mjs --plain
```

In Command Prompt or a POSIX shell, use raw input redirection, especially to
check the exact byte limit or encoding of a file:

```sh
node tools/desktop-plugins/glossary.mjs < tools/desktop-plugins/glossary.example.json
node tools/desktop-plugins/glossary.mjs --plain < tools/desktop-plugins/glossary.example.json
node --test tools/desktop-plugins/validate.test.mjs tools/desktop-plugins/glossary.test.mjs
```

The default result is a JSON preview with `status: "data-only"`,
`executable: false`, the descriptor and all terms. `--plain` writes only the
validated `source = replacement` lines in input order, separated by LF, without
a final newline. This is text for inspection or editing, not the JSON package.
Both outputs contain the terms: avoid logging private glossaries. Invalid data
exits 1 with no partial output. Unexpected arguments (including paths) exit 2.

### Format

One UTF-8 JSON array without a BOM, at most 16,384 bytes. Specify exactly these
six values, in order. There are no optional keys, paths or executable fields.

```json
[
  "entinygram.desktop.glossary.v1",
  "windows-x64",
  "example.desktop-uk",
  "1.0.0",
  "Desktop terms in Ukrainian",
  [["entinyGram", "entinyGram"], ["Drafts", "Чернетки"]]
]
```

1. Fixed glossary format, separate from the metadata preview below.
2. Fixed `windows-x64` target label, not an ABI or proof of compatibility.
3. Lowercase ASCII plugin ID as in the metadata preview, at most 80 characters.
4. Three numeric version components separated by dots, each 1–6 digits without
   leading zeros except `0`. No prerelease or build suffix.
5. One plain display name, not a localized object.
6. An ordered array of 1–64 pairs of strings. Each exact source may occur
   once. Matching is case-sensitive. Repeat the source as the replacement to
   keep that term untranslated. The resulting plain text must fit in 8,192
   UTF-8 bytes, including separators.

The name and every source and replacement are 1–64 UTF-16 units without
surrounding whitespace. They cannot contain controls, format or private-use
characters, unpaired surrogates, U+2028/U+2029, or any of
`=`, `@`, `#`, `:`, `/`, `\`. The format is data only. Review each pair before
using an untrusted package: a substitution can change what a message means.

## Metadata preview v1

This is an offline developer check for metadata, not a plugin engine, installer,
catalog verifier, ABI, or runtime compatibility check. A passing record is
**preview-only** and **not executable**. Nothing is registered in the client.

### Metadata contract

Provide one UTF-8 JSON object without a BOM, at most 8,192 bytes, with exactly
these seven fields. Duplicate keys are rejected, including escaped equivalents.

```json
{
  "format": "entinygram.desktop.metadata-preview.v1",
  "platform": "windows-x64",
  "id": "example.calendar",
  "version": "1.0.0",
  "name": "Calendar preview",
  "description": { "en": "Shows the metadata only", "uk": "Лише метадані" },
  "author": "Example author"
}
```

- `format` is the fixed string above, separate from any Android manifest.
- `platform` must be `windows-x64`, a preview target label only. It does not
  establish binary, API, host, or runtime compatibility.
- `id` is a lowercase, dot-separated ASCII identifier up to 80 characters.
  Each segment may contain digits and internal hyphens; the first starts with a letter.
- `version` is SemVer, including optional prerelease and build metadata, up to
  64 characters. It does not choose a host or permit upgrades.
- `name` (80 UTF-16 units) and `description` (512) are plain text, or a map
  with `en` and optionally `uk` and `ru`. `author` is plain text up to 80 units.
  Text must be nonempty, without surrounding whitespace, control characters,
  bidirectional controls, Unicode line separators, or unpaired surrogates.
  Future consumers must display it as literal text, not interpret links or markup.

No fields exist for privileges, entrypoints, network addresses, files, bytecode,
assets or commands. Android `.inu.js` and `.plugin` files and `.egengine`
archives cannot be imported here: their runtimes and host contracts are
different. Nothing in this tool authenticates a producer or verifies a release.
A reviewed Desktop host and permission model are separate future work.

### Check a local record

The validator reads only standard input and does not look up files or URLs.
In Command Prompt or a POSIX shell, from the repository root:

```sh
node tools/desktop-plugins/validate.mjs < manifest.json
node --test tools/desktop-plugins/validate.test.mjs
```

In PowerShell 7, run
`Get-Content -Raw -Encoding utf8 .\manifest.json | node tools/desktop-plugins/validate.mjs`.

A valid input prints one JSON result with `"status":"preview-only"` and
`"executable":false`. Invalid input exits 1; incorrect invocation exits 2.

## Offline scanner

From the repository root, build once with Cargo and a native C toolchain.
The resulting executable reads local inputs without running plugin code,
extracting files to disk, downloading modules or contacting URLs.

```powershell
cargo test --locked --manifest-path tools/plugin-scanner/Cargo.toml
cargo build --locked --manifest-path tools/plugin-scanner/Cargo.toml
tools/plugin-scanner/target/debug/plugin-analyzer.exe scan tools/desktop-plugins/preview.example.json
tools/plugin-scanner/target/debug/plugin-analyzer.exe scan ./local-plugins --json
```

Use a local file or dedicated directory. Recursion uses sorted entries,
up to 32 levels and 4,096 paths including the root. Windows reparse points
and UNC input are rejected. Supported suffixes are `.py`, `.plugin`, `.js`
(including `.inu.js`), `.zip` and `.json` (script v1 only). Other JSON,
including glossary packages, gives an incomplete report. Input is capped at
8 MiB, script JSON at 64 KiB, traversal at 96 artifacts and 24 MiB total.

JSON is an array of path and report pairs. A read failure carries an error
instead. Schema 1 includes a SHA-256 of accepted input bytes, engine, limits,
coverage, artifacts, decision and findings with rule, severity, confidence,
location and origins. Script locations refer to decoded source. Keep reports
private as they can contain paths, symbols and hosts.

| Exit | Meaning |
| --- | --- |
| 0 | Complete, below high risk |
| 1 | Any high (danger) or critical finding, even with incomplete coverage |
| 2 | Incomplete coverage, invalid invocation, unavailable input or no supported files |

The preview example can return 2 because the analyzer cannot fully resolve
flow through function parameters. Inspect limits even when findings are empty.

Ruleset `1.1.0-desktop.1` retains Android 1.1.0 IDs and severities, including
`dynamic-code` (eval and Function), `process-exec`, `file-access`, `network`,
`network-raw-ip`, `decode`, `remote-code` and `sensitive-to-network`.
Android-only DEX, JVM reflection, SDK hooks and inuGram grant checks remain
for inspecting Android inputs. They confer no Desktop capabilities.

Desktop heuristics flag the first match per source for each category.
`desktop-filesystem`, `desktop-network` and `desktop-blob` (4,096 or more
consecutive base64-like characters) are caution. `desktop-process`,
`desktop-import`, `desktop-obfuscation` (eight consecutive escapes),
`desktop-url` (cleartext, embedded user info or selected webhook destinations)
and `desktop-archive-path` (unsafe ZIP paths, links or collisions) are danger.
Text matches may include comments and strings. Neither a clean scan nor an
acknowledgement proves safety. Desktop uses a smaller, independent set of
[import checks](../../docs/desktop-plugin-plan.md#offline-review).

## QuickJS preview prototype

Use Bun 1.4.2 with the prepared worktree. This separate developer tool runs
code. Use only your own reviewed examples and synthetic inputs. It has no
Windows AppContainer and is never invoked by Telegram.

```sh
bun test tools/desktop-plugins
bun -e "import {preview} from './tools/desktop-plugins/preview.mjs'; console.log(preview(await Bun.file('tools/desktop-plugins/preview.example.json').bytes(), 'hello'))"
```

[The example](./preview.example.json) is one UTF-8 JSON array without BOM,
at most 65,536 bytes. Exactly seven strings are required, in order.

1. `entinygram.desktop.script.v1`
2. `windows-x64`
3. `inugram-quickjs`
4. ID up to 80 characters matching `[a-z][a-z0-9]*(?:[.-][a-z0-9]+)*`
5. Three numeric version components as for the glossary
6. `text.preview` as the sole permission
7. Nonempty JavaScript source without NUL or unpaired surrogates

The author can use `packTypeScript(id, version, source)` on their own TypeScript
to produce package bytes. Supply a standalone function without imports or
exports. Transpilation does not type-check. The manifest loader only validates
structure. It cannot verify authorship, syntax or behavior.

`preview(bytes, text)` starts a fresh QuickJS/Wasm child with an 8 MiB QuickJS
heap budget, 256 KiB stack setting and two-second process timeout. The guest
defines `function preview(text) { return text.toUpperCase(); }`. Both text
values must be synchronous strings of at most 8,192 UTF-8 bytes without NUL
or unpaired surrogates. No application bindings or module loader are supplied.
Never use the worker directly as the parent enforces the deadline.

The Desktop settings builder stages up to eight packages per account in Vault.
The switch starts off. Saving a replacement resets selection. Selection never
authorizes execution. To remove a package, open it, check Remove and save.
Python packages, Android manifests and all other grants are rejected.
