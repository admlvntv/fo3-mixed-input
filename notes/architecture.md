# Architecture

## How the plugin runs

1. FOSE scans `Data\FOSE\Plugins\*.dll` and loads each DLL
   (`vendor/fose/src/fose/fose/PluginManager.cpp`, `FindPluginDirectory` and
   `InstallPlugins`).
2. FOSE calls `FOSEPlugin_Query`. The plugin declines to load in the GECK,
   opens its log, records the exe file version and the FOSE and runtime versions,
   and returns false unless the runtime is 1.7.0.3.
3. FOSE calls `FOSEPlugin_Load`. The plugin reads `fo3_mixed_input.ini` next to
   the DLL, sets up the tuning log if it is on, and installs the look hook. The
   hook checks that the game's code at the hook site is the expected 7 bytes
   before it patches anything; if not, it logs why and leaves the game as it was.
4. Every frame the player look code reaches the hook where its stick and mouse
   paths meet (`notes/addresses.md`, "Look hook site"). In gamepad mode the hook
   adds the mouse's X and Y counts, times `fMouseScaleX`/`fMouseScaleY`, to the
   stick's X and Y. With `bMouseIgnoreZoom=1` it first divides the mouse counts
   by the factor the game is about to multiply the turn by ("Look turn scale"),
   so zoom does not slow the mouse. Seated, it leaves X undivided, because the
   game does not apply the factor to it ("Seated heading"). Fractions left by the factors carry over to
   the next frame. The game then applies invert-Y and `fMouseSensitivity` to the
   sum, as it does to the mouse in keyboard mode. Outside gamepad mode the hook
   does nothing, because the game already reads the mouse there.
5. With `bTuningLog=1`, the hook also hands each frame to the tuning log, which
   logs the dots per 360 worked out from the settings, and measures each full
   turn from the player's heading ("Look heading read").

| File | Purpose |
| --- | --- |
| `src/main.cpp` | Exports and the version check |
| `src/fose_api.h` | FOSE plugin ABI |
| `src/log.cpp` | Log file next to the DLL, rewritten on each launch |
| `src/settings.cpp` | Reads the INI |
| `src/look_hook.cpp` | The look hook: the patch, the asm stub and the mouse add |
| `src/zoom.h` | Reads the game's zoom turn factor, for `bMouseIgnoreZoom` |
| `src/tuning_log.cpp` | The tuning log, for `bTuningLog` |
| `src/game.h` | Game addresses the plugin uses, each named after its entry in `notes/addresses.md` |
| `src/version.cpp` | Version of the running exe |
| `data/fo3_mixed_input.ini` | Sample INI, shipped with releases; `deploy.sh` copies it if the game folder has none |

## Tested in game

- Mouse and right stick turn the camera together in first and third person.
- Menus (Pip-Boy, pause) do not move the camera behind them.
- Invert-Y applies to the mouse too.
- With `bMouseIgnoreZoom=1`, a full turn takes the same mouse counts with no
  weapon and aiming several weapons, scoped or not.
- Seated in a chair, the mouse no longer turns the view faster than standing.

## Known limits

- Hold-to-orbit mode (flag `0x0107BA67`, while the view button is held) passes
  through the hook too, but the game drops its vertical look in gamepad mode.
  Left alone on purpose.
- Mouse movement counts as input for the idle camera, which starts after 30
  seconds without any. It still starts with the gyro on and the controller on a
  desk; a gyro that keeps moving in the hand would hold it off ("Auto vanity mode" in `notes/addresses.md`).
- Only exe 1.7.0.3 (runtime `0x01070030`). See `notes/decisions.md`.
