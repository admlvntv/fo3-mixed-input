# Status and next step

Where the work stands, so any session on any machine can pick up from here.
Update this file at the end of every branch, in that branch's PR.

Last updated: 2026-12-20.

## In plain words

The plugin loads in the game, but it does nothing yet. The work so far is
finding out how the game handles input.

- The game connects to the mouse and reads its movement every frame, even when
  you play on a gamepad. So it doesn't block the mouse at the source. It reads
  the movement and throws it away later.
- One small function hands the mouse movement to the rest of the game, and 13
  places use it. The camera look is one of them, and that's where the game
  should be ignoring the mouse on a gamepad.
- The game keeps a "gamepad connected" switch that the thumbstick code checks.
  It may be what the game means by gamepad mode, but that isn't confirmed.

**Next step:** find the camera code among those 13 places, and the check there
that drops the mouse. Once it's found, the plugin can work around that check.

## Open pull requests

Check them first with `gh pr list`. If one that the next branch depends on is
still open, ask the user before branching.

- #4 `mouse-input-path`: the findings above, in `notes/addresses.md`.
- #5 `plain-pr-summaries`: the "In plain words" rule and PR template section.

## Next branch (proposal)

Confirm the scope with the user before starting.

Find which caller of `GetMouseAxis` (`notes/addresses.md`, "Mouse axis getter")
feeds the camera look, and the gamepad check there that drops the mouse.
Candidates are the X/Y pairs listed in that entry. The pair next to the
`XInputGetState` call at `0x00627691` is the first to look at. Also check
whether the readers of the "pad connected" byte (`notes/addresses.md`, "XInput
pad state") decide gamepad mode.

## How the work is done

- One small branch per chat session: a few small commits, then a PR the user
  merges. Propose the scope at the start of the session and confirm it.
- The user asked for the reverse engineering to be done directly in the
  session, not delegated to the `re-analyst` agent.
- Commits and PRs carry no attribution lines.

## Tooling that worked

- A linear disassembly of `.text`, kept outside the repo, then `grep`:
  `objdump -d -M intel --no-show-raw-insn -j .text Fallout3.exe > text.asm`
  (about 3.5M lines).
- `pefile` (run with `python3 -I`) to resolve IAT slots, GUIDs and strings.
- The Windows SDK headers in `.toolchain/winsdk/sdk/include/um/` (`dinput.h`,
  `Xinput.h`) for COM vtable order and struct layouts.
- REA (Ghidra) also works: `open_binary`, then `xrefs` and
  `resolve_containing_procedure`. The first analysis takes about 2 minutes. Call
  `close_binary` when done. It runs from the npx cache, so clearing the npm
  cache breaks it.
