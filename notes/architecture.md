# Architecture

## Now

1. FOSE scans `Data\FOSE\Plugins\*.dll` and loads each DLL
   (`vendor/fose/src/fose/fose/PluginManager.cpp`, `FindPluginDirectory` and
   `InstallPlugins`).
2. FOSE calls `FOSEPlugin_Query`. The plugin declines to load in the GECK,
   opens its log, records the exe file version and the FOSE and runtime versions,
   and returns false unless the runtime is 1.7.0.3.
3. FOSE calls `FOSEPlugin_Load`. The plugin logs success and does nothing else.

| File | Purpose |
| --- | --- |
| `src/main.cpp` | Exports and the version check |
| `src/fose_api.h` | FOSE plugin ABI |
| `src/log.cpp` | Log file next to the DLL, rewritten on each launch |
| `src/version.cpp` | Version of the running exe |

## Intended

The plugin leaves the game in gamepad mode and adds mouse movement to the camera
look input. It does nothing while a menu is open. Settings come from an INI file.

Where to read the mouse and where to add it to the look axis are open questions.
They need evidence from the 1.7.0.3 exe first.
