# Architecture

## Now

1. FOSE scans `Data\FOSE\Plugins\*.dll` and loads each DLL
   (`vendor/fose/src/fose/fose/PluginManager.cpp`, `FindPluginDirectory` and
   `InstallPlugins`).
2. FOSE calls `FOSEPlugin_Query`. The plugin declines to load in the GECK,
   opens its log, records the exe file version and the FOSE and runtime versions,
   and returns false unless the runtime is 1.7.0.3.
3. FOSE calls `FOSEPlugin_Load`. The plugin reads `fo3_mixed_input.ini` next to
   the DLL and installs the look hook.
4. Every frame the player look code reaches the hook where its stick and mouse
   paths meet (`notes/addresses.md`, "Look hook site"). In gamepad mode the hook
   adds the mouse's X and Y counts, times `fMouseScaleX`/`fMouseScaleY`, to the
   stick's X and Y. Fractions left by the factors carry over to the next frame.
   The game then applies invert-Y and `fMouseSensitivity` to the sum, as it
   does to the mouse in keyboard mode. Outside gamepad mode the hook does
   nothing, because the game already reads the mouse there.

| File | Purpose |
| --- | --- |
| `src/main.cpp` | Exports and the version check |
| `src/fose_api.h` | FOSE plugin ABI |
| `src/log.cpp` | Log file next to the DLL, rewritten on each launch |
| `src/settings.cpp` | Reads the INI |
| `src/look_hook.cpp` | The look hook: the patch, the asm stub and the mouse add |
| `src/game.h` | Game addresses the plugin uses, each named after its entry in `notes/addresses.md` |
| `data/fo3_mixed_input.ini` | Sample INI; `deploy.sh` copies it if the game folder has none |
| `src/version.cpp` | Version of the running exe |

## Not yet checked

- Whether the hook works in game. Nothing has run it yet.
- Menus: the hook sits in the same code as the stick look, so it should be
  quiet whenever the stick doesn't turn the camera. That is not tested.
- Hold-to-orbit mode (flag `0x0107BA67`, while the view button is held) passes
  through the hook too, but the game drops its vertical look in gamepad mode.
  Left alone on purpose. Ordinary third person works.
