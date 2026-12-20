#!/usr/bin/env bash
# PreToolUse hook for the re-analyst agent: blocks edits outside notes/addresses.md.
file="$(jq -r '.tool_input.file_path // empty')" || { echo "cannot parse hook input" >&2; exit 2; }
if [[ "$(realpath -m -- "$file")" != "$(realpath -m -- "$CLAUDE_PROJECT_DIR/notes/addresses.md")" ]]; then
    echo "re-analyst may only edit notes/addresses.md, not: $file" >&2
    exit 2
fi
