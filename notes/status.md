# Status and next step

Where the work stands, so any session on any machine can pick up from here.
Update this file at the end of every branch, in that branch's PR.

Last updated: 2026-12-20.

## In plain words

The plugin adds mouse movement (gyro, trackpad) to the right stick's camera look
in gamepad mode. It works in the game (tested 2026-12-20). Settings are in
`fo3_mixed_input.ini`: `fMouseScaleX`/`fMouseScaleY` scale the mouse per axis.

New on the `tuning-log` branch, tested in game on 2026-12-20: a tuning log for
setting up Steam Input's gyro and flick stick. With `bTuningLog=1` under
`[Debug]`, the log gives the dots per 360 (mouse counts for one full turn),
worked out from the settings and measured from full turns.

What the test showed:

- The worked-out and measured numbers agree, within 0.1%. So the formula is
  right: dots per 360 = 2π / (`fMouseScaleX` × `fMouseSensitivity` × f).
- f, the zoom factor, is not 1 when unzoomed, as we had guessed. It was
  0.733333 unzoomed and 0.333333 with the sniper scope. With the game's
  sensitivity at 0.002 and `fMouseScaleX` 1, that is 4284 dots per 360 unzoomed
  and 9425 with the sniper scope. Zoom slows the turn, the way the game does it
  in keyboard mode.
- What f is made of (we guess a fixed 75 divided by the field of view) is not
  checked.

**Next step:** the user merges PR #9. Then, if wanted, the next branch below.

## Open pull requests

Check them first with `gh pr list`. If one that the next branch depends on is
still open, ask the user before branching.

- `tuning-log`: the tuning log.

## Test in game (repeat after changes to the hook)

1. `scripts/build.sh`, then `scripts/deploy.sh --clear-log`. This also puts
   `fo3_mixed_input.ini` in `Data/FOSE/Plugins` if it isn't there. An INI that
   is already there is kept, so add `[Debug]` / `bTuningLog=1` to it by hand.
2. Start the game with a controller, and the "360 Controller" option on.
3. In first person, move the mouse (or the gyro). The camera should turn. The
   right stick should still turn it, and both at once should add up.
4. Check that a menu (Pip-Boy, pause) does not move the camera behind it, and
   that invert-Y applies to the mouse.
5. The log should have `look hook: installed at 0x0077C276` and, after the first
   mouse movement in gamepad mode, one `look hook: first mouse add` line.
6. Tune `fMouseScaleX`/`fMouseScaleY` in the INI (read at startup).

### Tuning log test

With `bTuningLog=1`, right stick untouched:

1. Unzoomed, turn a few full circles with the mouse, at different speeds. Each
   full circle writes a `tuning: full turn` line. The measured number should
   stay the same across speeds, and should match the computed one if the turn
   is in radians.
2. Aim down the sights, and with a scoped weapon, and turn a full circle each.
   The zoom factor in those lines says whether zoom slows the turn.
3. Note what is held at each line, and send the log.

What the lines settle: the units of the heading ("Look heading read" in
`notes/addresses.md`) and what the zoom factor f is ("Look turn scale").
Things that would make a measurement wrong: the stick moving (the plugin
starts over), a pause over 250 ms (starts over), and states where the game
does not turn the heading (vtable `+0x214` not 0, see "Look turn scale").

## Next branch (proposal)

Open choices, for the user:

- Steam Input wants one dots per 360 number, but the game's changes with zoom.
  An INI option could cancel f for the mouse, so gyro turns the same amount
  zoomed and unzoomed (flick stick stays exact while aiming), or keep it as it
  is now (gyro is slower while aiming, as with a real mouse).
- Find what the two floats behind f are, so the log can say whether the
  field of view setting changes the unzoomed number.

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
