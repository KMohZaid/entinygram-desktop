#!/usr/bin/env bash
set -euo pipefail

REPO="${ENTINY_REPO:-KMohZaid/entinygram-desktop}"
TAG="${1:-}"
PKG_NAME="entinygram-desktop-x86_64.pkg.tar.zst"

if ! command -v pacman >/dev/null 2>&1; then
  echo "error: pacman not found; this installer is for Arch Linux and Arch-based distros" >&2
  exit 1
fi

TMP_DIR="$(mktemp -d)"
trap 'rm -rf "$TMP_DIR"' EXIT

download_from() {
  local base_url="$1"
  curl -fsSLI "${base_url}/${PKG_NAME}" >/dev/null 2>&1 || return 1
  echo "Downloading ${PKG_NAME} from ${base_url}..."
  curl -fL --progress-bar "${base_url}/${PKG_NAME}" -o "${TMP_DIR}/${PKG_NAME}"
  if curl -fsSL "${base_url}/SHA256SUMS.txt" -o "${TMP_DIR}/SHA256SUMS.txt"; then
    echo "Verifying SHA-256 checksum..."
    (
      cd "$TMP_DIR"
      grep " ${PKG_NAME}$" SHA256SUMS.txt | sha256sum -c -
    )
  else
    echo "warning: SHA256SUMS.txt not found for this release, skipping checksum check" >&2
  fi
}

if [[ -n "$TAG" ]]; then
  download_from "https://github.com/${REPO}/releases/download/${TAG}"
else
  download_from "https://github.com/${REPO}/releases/latest/download" \
    || download_from "https://github.com/${REPO}/releases/download/arch-latest"
fi

echo "Installing with pacman..."
sudo pacman -U "${TMP_DIR}/${PKG_NAME}"
