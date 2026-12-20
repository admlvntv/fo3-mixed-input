# Status and next step

Where the work stands, so any session on any machine can pick up from here.
Update this file at the end of every branch, in that branch's PR.

Last updated: 2026-12-20.

## In plain words

The plugin now has its first real feature, and it works in the game (tested
2026-12-20).

- In gamepad mode, the game turns the camera with the right stick and ignores the
  mouse. The plugin now adds the mouse movement to the stick, so gyro or trackpad
  from Steam Input turns the camera too. The stick keeps working, and the menus
  are unchanged.
- The game's own invert-Y and mouse sensitivity settings apply to the mouse as
  well. On top of that, two settings in `fo3_mixed_input.ini` scale horizontal
  and vertical mouse movement separately (both 1.0 at first).
- Before patching, the plugin checks that the game's code is exactly what the
  notes describe. If it isn't, it patches nothing and writes why to its log.

- Tested in game: mouse and stick together turn the camera in first person, the
  menus work, and invert-Y flips both. The user chose to keep it that way: it
  matches keyboard mode. A negative `fMouseScaleY` un-inverts only the mouse.

**Next step:** merge the PR, then the tuning log below, in a new chat.

## Open pull requests

Check them first with `gh pr list`. If one that the next branch depends on is
still open, ask the user before branching.

- `look-mouse-hook`: the look hook, the INI and the sample INI.

## Test in game (repeat after changes to the hook)

1. `scripts/build.sh`, then `scripts/deploy.sh --clear-log`. This also puts
   `fo3_mixed_input.ini` in `Data/FOSE/Plugins` if it isn't there.
2. Start the game with a controller, and the "360 Controller" option on.
3. In first person, move the mouse (or the gyro). The camera should turn. The
   right stick should still turn it, and both at once should add up.
4. Check that a menu (Pip-Boy, pause) does not move the camera behind it, and
   that invert-Y applies to the mouse.
5. The log should have `look hook: installed at 0x0077C276` and, after the first
   mouse movement in gamepad mode, one `look hook: first mouse add` line.
6. Tune `fMouseScaleX`/`fMouseScaleY` in the INI (read at startup).

## Next branch (proposal): tuning log for dots per 360

The user wants numbers for tuning Steam Input's gyro and flick stick, in
particular dots per 360 (mouse counts for one full turn). Agreed on 2026-12-20
to do this in a new chat. Branch from `main` once PR #8 (`look-mouse-hook`) is
merged; if it is still open, ask the user.

What is known (`notes/addresses.md`, "Look turn scale"): a horizontal count
turns the player by `fMouseScaleX` × `fMouseSensitivity` × f, where f is 1
unless zoomed (guess). If the turn is in radians, dots per 360 =
2π / (`fMouseScaleX` × `fMouseSensitivity`). Units and f are unverified.

Proposed scope, to confirm with the user:

1. An INI switch, off by default, for a tuning log that writes the live
   `fMouseSensitivity` and the dots per 360 worked out from it, and a measured
   dots per 360: counts added against the change in the player's heading read
   from the game (vtable `+0x2BC` on the look handler's `this`; check first).
2. The user turns a few times unzoomed, then aiming/scoped, and the log
   settles the units and what zoom does.

Left alone on purpose: hold-to-orbit mode ("Hold-to-orbit look flags"), where
the game drops vertical look in gamepad mode. It only matters while the view
button is held.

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
