# building and installing on Linux (Arch Linux)

entinyGram Desktop integrates cleanly alongside official `telegram-desktop` on Linux:

- binary: `/usr/bin/entinygram`
- app ID / D-Bus / `.desktop` / icons: `dev.entaytion.entinygram`
- widget helper: `/usr/lib/entinyGram/TelegramWidgetHelper`
- data directory: `~/.local/share/entinyGram/` (separate from `~/.local/share/TelegramDesktop/`)

to test with an isolated profile:

```bash
entinygram -workdir /tmp/entiny-test
```

note: the optional crash report window and automatic restart after a crash are currently Windows-only.

## option 1: install prebuilt Arch binary package (from GitHub Actions)

1. In your GitHub fork, add `TG_API_ID` and `TG_API_HASH` under **Settings → Secrets and variables → Actions** (get them from `https://my.telegram.org`).
2. Run **Actions → Build Arch Linux package → Run workflow** (keep **Publish package to GitHub Releases** checked), or push a `v*` tag.
3. Install the published `.pkg.tar.zst` on Arch with one command (pacman automatically installs runtime dependencies from the Arch repos):

```bash
bash <(curl -fsSL https://raw.githubusercontent.com/KMohZaid/entinygram-desktop/linux-support/packaging/arch/install-bin.sh)
```

or install directly with `pacman -U` (trust the signing key once first):

```bash
curl -fsSL https://github.com/KMohZaid/entinygram-desktop/releases/download/arch-latest/entinygram-arch.gpg | sudo pacman-key --add -
sudo pacman-key --lsign-key 4E013D813C8DE8F971AD68C80A996AAC94D4ECBE
sudo pacman -U https://github.com/KMohZaid/entinygram-desktop/releases/download/arch-latest/entinygram-desktop-x86_64.pkg.tar.zst
```

If you downloaded the workflow artifact zip instead of publishing a release, unzip it and run:

```bash
sudo pacman -U ./entinygram-desktop-*-x86_64.pkg.tar.zst
```

## option 2: build natively on Arch Linux (`makepkg`)

`packaging/arch/PKGBUILD` builds against native Arch system packages (Qt6, FFmpeg, tlottie, OpenAL, OpenSSL, etc.) and compiles the pinned `td` (E2E only), `tg_owt`, and `wallet-engine` libraries from source.

1. Obtain your Telegram API credentials from `https://my.telegram.org`.
2. From a clone of this repository:

```bash
cd packaging/arch
TG_API_ID=<your_api_id> TG_API_HASH=<your_api_hash> makepkg -si
```

`makepkg -s` installs all required build and runtime dependencies from the official Arch repositories (`base-devel` must be installed first) and builds a native `.pkg.tar.zst` package.

Do not commit or hardcode `TG_API_ID` or `TG_API_HASH` into `PKGBUILD` or any tracked file.
