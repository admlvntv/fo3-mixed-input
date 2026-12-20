#!/usr/bin/env bash
# Downloads pinned reference sources into vendor/ (gitignored, never built or committed).
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

FOSE_URL=https://fose.silverlock.org/beta/fose_v1_3_beta2.7z
FOSE_SHA256=67be7d78fac301acac0491d34020ed2a0b98b9b06ce0b4f5ea26d9da21351e04
XNVSE_URL=https://github.com/xNVSE/NVSE.git
XNVSE_COMMIT=dfb7928077fd86e6498cb90af690547d1dd70de6

vendor="$root/vendor"
mkdir -p "$vendor"

if [[ ! -d "$vendor/fose" ]]; then
    curl -fsSL -o "$vendor/fose.7z" "$FOSE_URL"
    echo "$FOSE_SHA256  $vendor/fose.7z" | sha256sum -c -
    7z x -y -o"$vendor/fose" "$vendor/fose.7z" >/dev/null
fi

if [[ ! -d "$vendor/xnvse/.git" ]]; then
    git init -q "$vendor/xnvse"
    git -C "$vendor/xnvse" remote add origin "$XNVSE_URL"
fi
git -C "$vendor/xnvse" fetch -q --depth 1 origin "$XNVSE_COMMIT"
git -C "$vendor/xnvse" -c advice.detachedHead=false checkout -q "$XNVSE_COMMIT"
echo "vendor ready: FOSE v1.3 beta 2, xNVSE ${XNVSE_COMMIT:0:12}"
