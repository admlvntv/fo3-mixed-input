#!/usr/bin/env bash
# PostToolUse hook: builds after an edit under src/. Exit code 2 shows stderr to Claude.
file="$(jq -r '.tool_input.file_path // empty')" || { echo "build hook: cannot parse input" >&2; exit 2; }
file="$(realpath -m -- "$file")"
src="$(realpath -m -- "$CLAUDE_PROJECT_DIR/src")"
[[ "$file" == "$src"/* ]] || exit 0

if ! output="$("$CLAUDE_PROJECT_DIR/scripts/build.sh" 2>&1)"; then
    printf 'BUILD OR 32-BIT CHECK FAILED after editing %s\n%s\n' "$file" "$output" >&2
    exit 2
fi
