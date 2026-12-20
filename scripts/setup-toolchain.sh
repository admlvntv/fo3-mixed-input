#!/usr/bin/env bash
# Downloads the MSVC CRT and Windows SDK (x86) into .toolchain/ with xwin.
# Requires accepting the Microsoft license: https://go.microsoft.com/fwlink/?LinkId=2086102
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

XWIN_VERSION=0.10.0
XWIN_SHA256=d870eb4b2f390878af6da1ccd3cf321d22fcb72720984853b4be732ae597fc88

if [[ "${1:-}" != "--accept-license" ]]; then
    echo "Read https://go.microsoft.com/fwlink/?LinkId=2086102, then re-run with --accept-license" >&2
    exit 1
fi
for tool in clang-cl lld-link llvm-lib llvm-mt cmake ninja curl python3; do
    command -v "$tool" >/dev/null || { echo "missing tool: $tool" >&2; exit 1; }
done

dest="$root/.toolchain"
name="xwin-$XWIN_VERSION-x86_64-unknown-linux-musl"
mkdir -p "$dest"
curl -fsSL -o "$dest/$name.tar.gz" \
    "https://github.com/Jake-Shadle/xwin/releases/download/$XWIN_VERSION/$name.tar.gz"
echo "$XWIN_SHA256  $dest/$name.tar.gz" | sha256sum -c -
tar -xzf "$dest/$name.tar.gz" -C "$dest"

"$dest/$name/xwin" --accept-license --arch x86 --cache-dir "$dest/xwin-cache" \
    splat --output "$dest/winsdk"
rm -rf "$dest/xwin-cache"
echo "toolchain ready: $dest/winsdk"
