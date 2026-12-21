# desktop plugins design

## status

Windows x64 is the initial target. The offline tools recognize two independent
formats: a metadata preview and a data-only translation glossary with bounded
literal substitutions. See [format, example and CLI](../tools/desktop-plugins/README.md).
The preview does not authorize an import. Neither format supplies executable
code, authenticates a publisher, or installs Android plugins.

The Android inuGram provider couples its JavaScript host API to JNI and Android
classes. The exteraGram provider uses Python, Chaquopy and provider DEX. A
compatible CPU or language does not make those packages compatible with Desktop.
Android engine catalogs are not Desktop packages. Advertise only the API
that the Desktop host actually enforces.

## Offline review

The [scanner CLI](../tools/desktop-plugins/README.md#offline-scanner) uses a
local Rust snapshot of the Android engine scanner 1.1.0, engine revision
`fbea5227bdc75ac1f432d76553a7fe44d49b6f9e`. Keeping the parser, bounded
artifact traversal and schema together preserves rule IDs and local flow
analysis without shipping an Android loader. Pin Desktop changes separately
with `RULESET_VERSION` and the crate lockfile. Keep the synthetic regressions
when syncing. No Android binaries, sample downloads or sibling checkout are
needed to run the tool.

The app uses a smaller C++ check on the decoded source of each valid script
import or replacement. The preview lists medium risks for network, filesystem
and large encoded data, and high risks for dynamic loading, process access,
suspicious URLs and repeated character escapes. High risk requires an
initially unchecked acknowledgement before Save. The dialog retains the
reviewed bytes and rechecks account, switch and Vault state. Cancellation
discards consent. No scan record or execution grant is saved.

This check uses text patterns. It can match comments, miss aliases and miss
flows the CLI rates critical. It never starts the CLI or QuickJS. Python,
archives and other grants remain ineligible regardless of findings. Before
release, use synthetic JSON in a fresh profile to verify unchecked Save,
cancel, replacement, account changes, disabling the switch during review and
the unchanged stored bytes after a rejected import.

## Desktop runtime plan

1. **Local review.** Parse a separate, bounded Windows x64 package with exactly
   one operation, `text.preview`. Stage up to eight JS packages per account in
   Vault. Review the ID and version before saving. The global switch defaults
   off. Per-package selection is a local preference only. Replacing a package
   clears selection. Never migrate selection to execution consent.
2. **inuGram prototype.** Use the existing widget-sandbox QuickJS/Wasm artifact
   in a disposable offline child process with a deadline and heap limit.
   Provide only synchronous `preview(text)` returning a string. Transpile TS
   before packaging. Test with synthetic inputs. The prototype has no Windows
   sandbox certification and must stay disconnected from Telegram.
3. **Windows integration gate.** Build a separate signed helper, with a
   default-off CMake option and a pinned local runtime. Require a restricted
   AppContainer, no capabilities, a job with memory, process and time limits,
   inherited IPC handles only, and kill on cancellation or account change.
   Verify denial of file, network, clipboard and process access on Windows.
   Require fresh consent tied to the payload and explicit input for every run.
   Render bounded output as plain text. Never send or edit a message.
4. **exteraGram feasibility.** Reject Python packages until the same gate
   passes for an independent CPython 3.11 worker. Keep publisher verification
   and distribution separate from local staging.

Android grants, action rows and BasePlugin settings suggest future declarative
host controls. Only the host may own those controls and their account state.
Exclude JNI, JVM reflection, Xposed, DEX, Chaquopy, Telegram objects, request
interception, update or send hooks, timers, arbitrary imports and Android
catalogs. No Android plugin is accepted as a Desktop package.

## Runtime packaging and Python decision

The checkout contains widget-sandbox's QuickJS/Wasm build (revision b526a81)
and FFI under `Telegram/ThirdParty/widget-sandbox/packages/quickjs-wasm`.
The [offline prototype](../tools/desktop-plugins/README.md#quickjs-preview-prototype)
uses those files directly. No native Windows QuickJS library or Python 3.11
DLL was located in Libraries or Telegram/ThirdParty. No download is required
for the prototype. The Telegram target lists only the registry and UI.

Proposed CMake hook, deliberately inactive until isolation tests pass.
Guard a standalone `entiny_plugin_worker` executable with
`WIN32 AND ENTINY_PLUGIN_WORKER` (option default OFF), require x64 and
an explicitly provided, pinned QuickJS static library and headers or a reviewed
Wasm host. Link runtime dependencies privately to that executable only.
Fail configuration on missing inputs. Package and sign the helper separately.
Do not launch a system interpreter or depend on Bun in the released client.

Embedding CPython inside Telegram would expose the client to interpreter
faults and native modules. Prefer a second disposable helper embedding a
pinned CPython 3.11 distribution with isolated initialization, a fixed module
path and no environment, user site, pip, ctypes or third-party extensions.
These measures reduce the exposed API. The Windows boundary is still required.
A Desktop adapter could translate a subset of BasePlugin lifecycle and
create_settings into a single invocation and validated checkbox descriptors.
get_setting could receive bounded values for this plugin only. Never expose
the Vault, client_utils, hook_utils, Java bridge or account objects. The
current loader recognizes `exteragram-python311` only to reject it explicitly.
There is no interpreter, Python installation, migration or runtime fallback.

## In-app glossary (source only, not built or tested in the client)

Open **Settings > entinyGram > AI and translator > Translator > Glossary plugin**
and select **Choose JSON**. The client checks the local file independently of
the CLI. Review the identity labels and every pair before selecting **Apply**.
Try the [six-rule example](../tools/desktop-plugins/glossary.example.json).

Each account has one imported slot in its encrypted Vault. Only the validated
rules are retained, not the path or the package identity. Import replaces that
slot; confirmed **Remove** clears it. Neither action modifies the personal
glossary. On the same source term a personal rule wins; among overlapping terms
the longest match wins. Keep the JSON to restore a previous set of rules.

The separate **Translation glossary** switch is off by default. Import does not
enable it. Outgoing plain-text translation uses the rules locally, not an
incoming message hook or an executable plugin. Selecting a provider, translation
consent and the target language are independent of the package.

## milestones

1. **Metadata preview:** recognize one strict Desktop-only descriptor with a
   Windows x64 target. Treat all fields as untrusted plain display text. No
   entrypoint, URL, archive contents, permissions, downloads, or execution.
2. **Data-only extension:** the first allowlisted payload is a glossary, not
   an alternate spelling of a metadata record. Its six-element array and
   exact source/replacement pairs allow strict parsing without accepting
   duplicate object keys. The CLI previews every rule or exports plain text.
   In-app verification still needs a fresh profile: check cancellation,
   switching accounts, replacing an imported set, personal overrides and
   removal, including persistence across restarts.
3. **Optional code runtime:** design a small Desktop API independently of Android
   internals. Begin with a user-invoked text preview that operates only on text
   supplied to it. Keep execution outside the Telegram process; scope each grant
   to a precise operation and deny unspecified access. A worker process alone
   is not a sandbox; enforce and test Windows isolation. No direct access to
   chats, credentials, storage, network, clipboard, or background hooks.
4. **Trusted distribution:** only after runtime isolation is proven, bind the
   signed metadata to package payloads, pin publisher trust, check compatible
   host versions before install, and require explicit consent for new grants.
   Failed updates must leave the previous installation untouched.

Before any in-app release, verify cross-platform rejection, cancellation,
rollback, resource limits, malformed descriptors, revoked publishers and consent
changes. Use disposable profiles and synthetic data during integration tests.
