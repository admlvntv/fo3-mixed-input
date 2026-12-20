#!/usr/bin/env bash
# Copies the built DLL, and the INI if there is none yet, to the game's
# Data/FOSE/Plugins.
# Usage: deploy.sh [--clear-log]
# The game folder comes from FO3_DIR, or else from the gitignored file .fo3-dir
# in the repo root, which holds just the path.
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
game="${FO3_DIR:-}"
if [[ -z "$game" && -f "$root/.fo3-dir" ]]; then
    game="$(<"$root/.fo3-dir")"
fi
[[ -n "$game" ]] || { echo "game folder not set: set FO3_DIR or write the path to $root/.fo3-dir" >&2; exit 1; }
dll="$root/build/fo3_mixed_input.dll"
plugins="$game/Data/FOSE/Plugins"

case "${1:-}" in
    ""|--clear-log) ;;
    *) echo "usage: $0 [--clear-log]" >&2; exit 1 ;;
esac
[[ -f "$game/Fallout3.exe" ]] || { echo "no Fallout3.exe in: $game (check FO3_DIR or .fo3-dir)" >&2; exit 1; }
python3 "$root/scripts/verify-dll.py" "$dll"
[[ -f "$game/fose_1_7.dll" ]] || echo "warning: fose_1_7.dll is not in the game folder; FOSE will not load the plugin" >&2

mkdir -p "$plugins"
install -m 644 "$dll" "$plugins/"
echo "deployed: $plugins/fo3_mixed_input.dll"
# The INI is copied only once, so settings tuned in the game folder are kept.
if [[ -f "$plugins/fo3_mixed_input.ini" ]]; then
    echo "kept: $plugins/fo3_mixed_input.ini"
else
    install -m 644 "$root/data/fo3_mixed_input.ini" "$plugins/"
    echo "deployed: $plugins/fo3_mixed_input.ini"
fi
if [[ "${1:-}" == --clear-log ]]; then
    rm -f "$plugins/fo3_mixed_input.log"
    echo "cleared: $plugins/fo3_mixed_input.log"
fi
