#!/usr/bin/env bash
# Copies the built DLL to the game's Data/FOSE/Plugins.
# Usage: deploy.sh [--clear-log]    Override the game folder with FO3_DIR.
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
game="${FO3_DIR:?set FO3_DIR to the game folder}"
dll="$root/build/fo3_mixed_input.dll"
plugins="$game/Data/FOSE/Plugins"

case "${1:-}" in
    ""|--clear-log) ;;
    *) echo "usage: $0 [--clear-log]" >&2; exit 1 ;;
esac
[[ -f "$game/Fallout3.exe" ]] || { echo "no Fallout3.exe in: $game (set FO3_DIR)" >&2; exit 1; }
python3 "$root/scripts/verify-dll.py" "$dll"
[[ -f "$game/fose_1_7.dll" ]] || echo "warning: fose_1_7.dll is not in the game folder; FOSE will not load the plugin" >&2

mkdir -p "$plugins"
install -m 644 "$dll" "$plugins/"
echo "deployed: $plugins/fo3_mixed_input.dll"
if [[ "${1:-}" == --clear-log ]]; then
    rm -f "$plugins/fo3_mixed_input.log"
    echo "cleared: $plugins/fo3_mixed_input.log"
fi
