#!/usr/bin/env bash
# Builds build/fo3_mixed_input.dll and verifies that it is a 32-bit FOSE plugin.
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
build="$root/build"

# The edit hook can start overlapping builds; run them one at a time.
mkdir -p "$build"
exec 9>"$build/.lock"
flock 9

if [[ ! -f "$build/build.ninja" ]]; then
    cmake -S "$root" -B "$build" -G Ninja \
        -DCMAKE_TOOLCHAIN_FILE="$root/cmake/clang-cl-i686.cmake" \
        -DCMAKE_BUILD_TYPE=RelWithDebInfo
fi
cmake --build "$build"
python3 "$root/scripts/verify-dll.py" "$build/fo3_mixed_input.dll"
