# Status and next step

Where the work stands, so any session on any machine can pick up from here.
Update this file at the end of every branch, in that branch's PR.

Last updated: 2026-12-20 (the guide).

## In plain words

The plugin adds mouse movement (gyro, trackpad) to the right stick's camera look
in gamepad mode. It works in the game (tested 2026-12-20). Settings are in
`fo3_mixed_input.ini`: `fMouseScaleX`/`fMouseScaleY` scale the mouse per axis.

Merged in PR #9, tested in game on 2026-12-20: one dots per 360
(mouse counts for a full turn) for Steam Input's gyro and flick stick, with
every weapon, aiming or not.

- The game slows the camera turn by the zoom: a little even unzoomed, and more
  while aiming down the sights, by a different amount per weapon. With
  `bMouseIgnoreZoom=1` (`[Look]`, the default) the plugin undoes that for the
  mouse only. The right stick keeps the game's behavior.
- Dots per 360 = 2π / (`fMouseScaleX` × `fMouseSensitivity`). At the game's
  sensitivity of 0.002 and `fMouseScaleX` 1 that is 3142. In the test, full
  turns with no weapon, a pistol, an assault rifle and a scoped sniper rifle
  all measured 3136 to 3145.
- With `bTuningLog=1` (`[Debug]`, off by default) the log gives that number
  worked out from the settings, and measured on every full turn.
- Not the plugin's doing, but needed: KDE accelerated Steam's virtual mouse
  devices, which made fast flicks and sweeps turn further than slow ones. They
  were set to KDE's flat acceleration profile (in `~/.config/kcminputrc`) on
  2026-12-20, which fixed it. On a new machine, check that first.

`docs/steam-input.md` (branch `steam-input-guide`) is the user guide: the
KDE flat profile, working out the number, and the Steam layout (Gyro To Mouse,
Flick Stick, Pixels Per 360°). The Steam menu names come from Valve's 2023
beta notes and community guides, not from a check on this machine.

**Next step:** the user merges the guide's PR.

## Open pull requests

Check them first with `gh pr list`. If one that the next branch depends on is
still open, ask the user before branching.

- `steam-input-guide`: the Steam Input setup guide.

## Test in game (repeat after changes to the hook)

1. `scripts/build.sh`, then `scripts/deploy.sh --clear-log`. This also puts
   `fo3_mixed_input.ini` in `Data/FOSE/Plugins` if it isn't there. An INI that
   is already there is kept: add new keys to it by hand (missing keys take
   their defaults).
2. Start the game with a controller, and the "360 Controller" option on.
3. In first person, move the mouse (or the gyro). The camera should turn. The
   right stick should still turn it, and both at once should add up.
4. Check that a menu (Pip-Boy, pause) does not move the camera behind it, and
   that invert-Y applies to the mouse.
5. The log should have `look hook: installed at 0x0077C276` and, after the first
   mouse movement in gamepad mode, one `look hook: first mouse add` line.
6. With `bTuningLog=1`, right stick still: turn full circles with no weapon and
   aiming several weapons. Every `tuning: full turn` line should measure the
   same dots per 360 as the computed one.

## Next branch (proposal)

Nothing is planned. Ideas, for the user to pick from:

- Find what the two floats behind the zoom factor are, so the notes can say
  whether the field of view setting matters (with `bMouseIgnoreZoom=1` it no
  longer changes the dots per 360).
- Check the guide's Steam menu names against the Steam client, and correct
  them if they moved.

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
