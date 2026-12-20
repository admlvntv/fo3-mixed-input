# Status and next step

Where the work stands, so any session on any machine can pick up from here.
Update this file at the end of every branch, in that branch's PR.

Last updated: 2026-12-20.

## In plain words

The plugin loads in the game, but it does nothing yet. The work so far is
finding out how the game handles input. That part is now mostly done.

- The game reads the mouse every frame, even in gamepad mode.
- "Gamepad mode" is one simple test: a controller is plugged in, and the
  "360 Controller" option in Settings → Controls is on. Turning that option
  off is the game's own way back to keyboard and mouse.
- The code that turns the player's view asks that test once a frame. In
  gamepad mode it reads the right stick, otherwise it reads the mouse. It
  never reads both. After that, both go through the same steps: invert-Y,
  the sensitivity setting, then the turn.
- So the plugin doesn't need to undo a check. It can add the mouse movement
  to the stick's result at the point where the two paths meet.

**Next step:** a design choice for the user (see below), then the first hook.

## Open pull requests

Check them first with `gh pr list`. If one that the next branch depends on is
still open, ask the user before branching.

- `camera-look-mouse`: the gamepad-mode test and the look code, in
  `notes/addresses.md` ("Gamepad mode", "Camera look").

## Next branch (proposal)

Confirm the scope with the user before starting. It needs these decisions:

1. Where to add the mouse. Proposed: a hook where the stick and mouse paths
   meet in the look code ("Look input source switch"). In gamepad mode it adds
   the mouse X and Y, times an INI multiplier, to the stick's X and Y. The
   game's invert-Y and `fMouseSensitivity` then apply to both. The other
   option, making the game think it is not in gamepad mode, would turn off the
   stick and switch the menus too, so it is not proposed.
2. How to scale the mouse. The stick path already scales for frame time and
   look speed. Raw mouse counts don't need that. Proposed: raw counts times one
   INI factor, tuned in game.
3. A second look branch (`0x0107BA5B`/`0x0107BA67`, possibly third person)
   drops vertical look in gamepad mode. Leave it for later, or include it?

The hook needs the game running to test.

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
