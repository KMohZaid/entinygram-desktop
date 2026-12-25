<p align="center">
  <img src="assets/banner.svg" width="100%" alt="entinyGram Desktop" />
</p>

# entinyGram Desktop

an independent StGit patchset on top of [Telegram Desktop](https://github.com/telegramdesktop/tdesktop), currently targeting Windows x64.

[releases](https://github.com/entinyGram/desktop/releases) · [website](https://entaytion.is-a.dev/entinygram) · [channel](https://t.me/entinyGram) · [donate](https://entaytion.is-a.dev/donate)

> **early beta.** the Windows x64 build compiles. most changes still need testing in the app, and the Android feature port is in progress.

## highlights

open **settings → entinyGram** to find the fork’s options. see [FEATURES.md](FEATURES.md) for the full list.

- **ghost mode** — separate switches for read receipts, story views, online status and typing.
- **deleted messages and edit history** — keep deleted messages locally and browse earlier versions of edited messages.
- **protected content** — copy or save where the desktop client supports it, and forward text as a new message.
- **translation** — translate selected text or a draft, or translate outgoing messages before sending.
- **chat list** — keep unread chats first, sort them by name and hide folder counters.
- **appearance** — Material 3 themes, AMOLED, Overused Grotesk and customizable message menus.

## docs

| guide | contents |
| --- | --- |
| [all features](FEATURES.md) | features and limitations in the desktop fork |
| [windows build guide](docs/skills/gotcha/SKILL.md#10-building) | dependencies, configuration and Release build |
| [linux build guide](docs/building-linux.md) | native Arch Linux `PKGBUILD` and prebuilt `.pkg.tar.zst` install |
| [patch workflow](docs/workflow.md) | upstream revision, stack restore and export |
| [docs index](docs/README.md) | contributor guides |

## quick start

this beta is available as source. restore the upstream worktree and apply the patches before running `setup`. [Restore instructions](docs/workflow.md#restore-on-a-new-machine).

```sh
git clone https://github.com/entinyGram/desktop.git entinyGram-desktop
cd entinyGram-desktop
bun install
```

## credits

built on [Telegram Desktop](https://github.com/telegramdesktop/tdesktop). some features came from [entinyGram for Android](https://github.com/entinyGram/android) and [inuGram](https://github.com/teidesu/inugram), with attribution in [FEATURES.md](FEATURES.md).

themes are based on [MaterialGram](https://github.com/kukuruzka165/materialgram) by kukuruzka165. Overused Grotesk is by Bao Nguyen / RandomMaerks.

## license

the desktop project uses the [GNU GPL v3](LICENSE). [Overused Grotesk](src/fork/fonts/OFL.txt) and the [settings icons](src/fork/icons/LICENSE) come with their own licenses.
