# Status and next step

Where the work stands, so any session on any machine can pick up from here.
Update this file at the end of every branch, in that branch's PR.

Last updated: 2027-01-01.

## Where it stands

The camera part is finished, tested in game, and first released as 1.0.0.

The Pip-Boy map can take the mouse too in gamepad mode (`bMapMouse`, off by
default). Finished and tested in game on 2026-12-21; part of 1.1.0.

- Moving the mouse moves the view over the map, with no button held. Left click
  fast travels and right click sets the marker, at the map's crosshair.
- The gamepad keeps working as before: left stick up and down zooms, right stick
  moves the map, A fast travels.

The README starts with a demo clip, `docs/media/demo.gif`. Its input is
scripted and the controller's tilt is worked out from the mouse movement, so it
shows no real gyro and no flick stick. The full-quality video is attached to the
1.1.0 release, and the README links to it there. `scripts/demo/README.md` says how
to make the clip again.

The mod is also on Nexus Mods, at <https://www.nexusmods.com/fallout3/mods/27910>,
since 2027-01-01, starting with 1.1.0.

The code was tidied up for readability after 1.1.0, with no change meant to how
the plugin behaves. The three assembly stubs compile to the same instructions as
before. It has not been run in the game since: do the test below before the next
release.

Next: explain the code to readers who don't know reverse engineering. That means
a background section and a worked example in `architecture.md`, and a plain
description above each assembly stub.

## Releasing

Raise both version constants in `src/main.cpp` in a PR. After it is merged, push
a tag `v<version>` on `main`; `release.yml` builds and publishes the zip. Then
add a short description of what is new above "What's Changed" in the release.

Upload the same zip to the Nexus Mods page by hand, and raise the version there
too.

## Known limits

- Exe 1.7.0.3 only, because FOSE supports nothing newer. Steam ships 1.7.0.4;
  see `notes/decisions.md`.
- Hold-to-orbit mode drops vertical look in gamepad mode ("Hold-to-orbit look
  flags" in `notes/addresses.md`). Left alone on purpose.
- Mouse movement counts as input for the idle camera, which starts after 30
  seconds without any. It still starts with the gyro on and the controller on a
  desk; a gyro that keeps moving in the hand would hold it off ("Auto vanity
  mode" in `notes/addresses.md`).
- With `bMapMouse=1`, pressing a keyboard key such as an arrow key while moving
  the mouse on the map counts that frame's movement twice ("Menu gamepad
  dispatch" in `notes/addresses.md`). The keys do work in gamepad mode (tested),
  but the extra movement lasts one frame and has not been noticed in game. Left
  alone on purpose.
- On Linux the desktop may accelerate Steam's virtual mouse, which makes fast
  turns go further than slow ones. `docs/steam-input.md` says how to turn it
  off on KDE Plasma.
- Developed and tested on an exe downgraded with the Fallout Anniversary
  Patcher. A stock 1.7.0.3 exe has not been compared against it; each
  hook refuses to patch if the bytes it replaces differ, and logs why.

- `nan` or `inf` as a scale in the INI is accepted as a number. In the look hook
  it breaks the leftover carried between frames until the game restarts. To be
  fixed in its own PR.

## Test in game (repeat after changes to a hook)

Setup:

1. `scripts/build.sh`, then `scripts/deploy.sh --clear-log`. This also puts
   `fo3_mixed_input.ini` in `Data/FOSE/Plugins` if it isn't there. An INI that
   is already there is kept: add new keys to it by hand (missing keys take
   their defaults).
2. Start the game with a controller, and the "360 Controller" option on.

The camera:

3. In first person, then in third, move the mouse (or the gyro). The camera
   should turn. The right stick should still turn it, and both at once should
   add up.
4. Check that a menu (Pip-Boy, pause) does not move the camera behind it, and
   that invert-Y applies to the mouse.
5. The log should have `look hook: installed at 0x0077C276` and, after the first
   mouse movement in gamepad mode, one `look hook: first mouse add` line.
6. With `bTuningLog=1`, right stick still: turn full circles with no weapon and
   aiming several weapons. Every `tuning: full turn` line should measure the
   same dots per 360 as the computed one.
7. With `bMouseIgnoreZoom=1`, sit in a chair in first person: a sideways mouse
   movement should turn the view as far as the same one does standing.

The map:

8. Add `[Map]` and `bMapMouse=1` to the INI in the game folder. The log should
   have two `map hook, ...: installed` lines.
9. On the world map and the local map: the view moves the way the mouse does, and
   stops at the edges. Zoomed in and out too.
10. Left click on a discovered place asks to fast travel; right click asks to set
    the marker. While the question is open the mouse does nothing.
11. The gamepad still works: left stick up and down zooms, right stick moves the
    map, A fast travels, X sets the marker. A and X must also work while the mouse
    or gyro is moving.
12. The quest, notes and radio tabs don't react to the mouse. With `bMapMouse=0`
    the map doesn't either.

## Ideas for later

- A demo clip played by hand with a real gyro. The Steam Controller's raw reports
  can be read while Steam uses it (`/dev/hidraw*`, report 0x42, about 260 per
  second, gyro included), so the overlay could show the real motion.
- A mouse cursor in the other menus. The game has its own switch for it ("Cursor
  active byte" in `notes/addresses.md`), but about 40 places check it, so it
  needs an investigation first.
- Optional checks of the zoom factor in game, with `bTuningLog=1`: in third
  person, unzoomed, it should read 1; after the console command
  `SetCameraFOV 90 90` it should read 1 in first person too.
- Check the Steam menu names in `docs/steam-input.md` against the Steam client.
  They come from Valve's 2023 beta notes and community guides.

## How the work is done

- One small branch per chat session: a few small commits, then a PR the
  maintainer merges. Propose the scope at the start of the session and confirm it.
- The maintainer asked for the reverse engineering to be done directly in the
  session, not delegated to an agent.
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
