# Architecture

Fallout 3 reads either the right stick or the mouse for the camera, never both.
The plugin keeps the game in gamepad mode and patches one instruction, at the
point where the stick and mouse paths of the look code meet. There it adds the
mouse movement to the stick's.

Names in quotes, such as "Look hook site", are entries in `addresses.md`. Why it
was built this way is in `decisions.md`; known limits and the in-game test steps
are in `status.md`.

## Source files

| File | Purpose |
| --- | --- |
| `src/main.cpp` | Entry points FOSE calls, and the version check |
| `src/look_hook.cpp` | The look hook: the patch, the asm stub and the mouse add |
| `src/zoom.h` | Reads the game's zoom factor, for `bMouseIgnoreZoom` |
| `src/tuning_log.cpp` | The tuning log, for `bTuningLog` |
| `src/settings.cpp` | Reads the INI |
| `src/log.cpp` | Log file next to the DLL, rewritten on each launch |
| `src/version.cpp` | File version of the running exe |
| `src/game.h` | Every game address the plugin uses, each named after its entry in `addresses.md` |
| `src/fose_api.h` | FOSE plugin ABI |
| `src/exports.def` | Exports the two entry points under undecorated names |
| `data/fo3_mixed_input.ini` | Sample INI, shipped with releases |

## At startup

1. **FOSE loads the DLL** from `Data\FOSE\Plugins`.
2. **`FOSEPlugin_Query`** opens the log and records the exe, FOSE and runtime
   versions. It refuses to load in the GECK (the editor) or on any runtime other
   than 1.7.0.3.
3. **`FOSEPlugin_Load`** reads `fo3_mixed_input.ini` next to the DLL, sets up the
   tuning log and installs the look hook.
4. **The hook** checks that the 7 bytes at "Look hook site" are the expected
   ones, then replaces them with a jump to its own code. If they differ, it logs
   that and leaves the game as it was.

## Every frame

The look code reaches the hook with this frame's X and Y in hand. Outside gamepad
mode the hook does nothing, because the game has already read the mouse. In
gamepad mode it works out, for each axis:

```
added = mouse counts × fMouseScale / zoom factor + rest from the last frame
```

- **Mouse counts** are the raw movement the game reads each frame but ignores in
  gamepad mode ("OSInputGlobals mouse state").
- **Zoom factor:** the game later multiplies the whole turn by this, which slows
  it when aiming ("Look turn scale"). With `bMouseIgnoreZoom=1`, dividing by it
  first cancels that for the mouse. With 0, the hook leaves the division out.
- **Seated:** the game does not apply the zoom factor to X, so the hook does not
  divide X by it either ("Seated heading").
- **Rest:** the game takes whole numbers. The fraction cut off is carried over to
  the next frame, so slow movement is not lost.

The hook adds the result to the stick's X and Y and hands back to the game, which
applies invert-Y and `fMouseSensitivity` to the sum, as it does to the mouse in
keyboard mode.

## Tuning log

With `bTuningLog=1`, the hook also passes each gamepad-mode frame to the tuning
log. That logs the dots per 360 worked out from the settings, and measures them
from the player's heading ("Look heading read") on each full turn made with the
mouse alone.
