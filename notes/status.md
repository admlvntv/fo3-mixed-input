# Status and next step

Where the work stands, so any session on any machine can pick up from here.
Update this file at the end of every branch, in that branch's PR.

Last updated: 2026-12-20.

## In plain words

The plugin is feature-complete and tested in game. In gamepad mode it adds
mouse movement (Steam Input gyro, flick stick, trackpad) to the right stick's
camera look, with one dots per 360 for every weapon, aiming or not. The README
is the entry point for players; `docs/steam-input.md` is the setup guide.

The source comments explain the asm stub, the patch bytes and the terms used, for
readers new to the code.

**Next step:** release 1.0.1, the seated mouse look fix (see "Releases"). No
other work is planned.

## Releases

Released: 1.0.0. Next: 1.0.1, the seated mouse look fix. To release: raise both
version constants in `src/main.cpp` in a PR, and after it is merged push a tag
`v<version>` on `main`. `release.yml` builds and publishes the zip.

## Open pull requests

Check them with `gh pr list`. If one that the next branch depends on is still
open, ask before branching.

## Known limits

- Exe 1.7.0.3 only, because FOSE supports nothing newer. Steam ships 1.7.0.4;
  see `notes/decisions.md`.
- Hold-to-orbit mode drops vertical look in gamepad mode ("Hold-to-orbit look
  flags" in `notes/addresses.md`). Left alone on purpose.
- On Linux the desktop may accelerate Steam's virtual mouse, which makes fast
  turns go further than slow ones. `docs/steam-input.md` says how to turn it
  off on KDE Plasma.
- Developed and tested on an exe downgraded with the Fallout Anniversary
  Patcher. A stock 1.7.0.3 exe has not been compared against it; the hook
  refuses to patch if its 7 bytes differ, and logs why.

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
7. With `bMouseIgnoreZoom=1`, sit in a chair in first person: a sideways mouse
   movement should turn the view as far as the same one does standing.

## Ideas for later

- Optional checks of the zoom factor in game, with `bTuningLog=1`: in third
  person, unzoomed, it should read 1; after the console command
  `SetCameraFOV 90 90` it should read 1 in first person too.
- Check the Steam menu names in `docs/steam-input.md` against the Steam client.
  They come from Valve's 2023 beta notes and community guides.

## How the work is done

- One small branch per chat session: a few small commits, then a PR the
  maintainer merges. Propose the scope at the start of the session and confirm it.
- The maintainer asked for the reverse engineering to be done directly in the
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
