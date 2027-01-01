# Architecture

Fallout 3 reads either the right stick or the mouse for the camera, never both.
The plugin keeps the game in gamepad mode and adds the mouse movement to the
stick's, in two places:

- **The camera:** one patched instruction, at the point where the stick and mouse
  paths of the look code meet.
- **The Pip-Boy map**, only with `bMapMouse=1`: two patched places in the map
  menu's stick code.

Names in quotes, such as "Look hook site", are entries in `addresses.md`. Why it
was built this way is in `decisions.md`; known limits and the in-game test steps
are in `status.md`.

## Source files

| File | Purpose |
| --- | --- |
| `src/main.cpp` | Entry points FOSE calls, and the version check |
| `src/look_hook.cpp` | The look hook: the patch, the asm stub and the mouse add |
| `src/map_hook.cpp` | The map hooks, for `bMapMouse`: mouse panning and clicks on the Pip-Boy map |
| `src/patch.cpp` | Checks the game's bytes and writes a jump over them, for both hooks |
| `src/tuning_log.cpp` | The tuning log, for `bTuningLog` |
| `src/settings.cpp` | Reads the INI |
| `src/log.cpp` | Log file next to the DLL, rewritten on each launch |
| `src/version.cpp` | File version of the running exe |
| `src/plugin_path.cpp` | Paths of the log and the INI, next to the DLL |
| `src/game_access.h` | Reads the game's memory and calls its functions, so the other files don't handle raw addresses |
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
   tuning log and installs the look hook, and the map hooks if `bMapMouse=1`.
4. **Each hook** checks that the bytes at its place in the game ("Look hook
   site", "Map hook sites") are the expected ones, then replaces them with a jump
   to its own code. If they differ, it logs that and leaves the game as it was.

## The camera, every frame

The look code reaches the look hook with this frame's X and Y in hand. Outside gamepad
mode the hook does nothing, because the game has already read the mouse. In
gamepad mode it works out, for each axis:

```
added = mouse counts × fMouseScale / zoom factor + leftover from the last frame
```

- **Mouse counts** are the raw movement the game reads each frame but ignores in
  gamepad mode ("OSInputGlobals mouse state").
- **Zoom factor:** the game later multiplies the whole turn by this, which slows
  it when aiming ("Look turn scale"). With `bMouseIgnoreZoom=1`, dividing by it
  first cancels that for the mouse. With 0, the hook leaves the division out.
- **Seated:** the game does not apply the zoom factor to X, so the hook does not
  divide X by it either ("Seated heading").
- **Leftover:** the game takes whole numbers. The fraction cut off is carried over to
  the next frame, so slow movement is not lost.

The hook adds the result to the stick's X and Y and hands back to the game, which
applies invert-Y and `fMouseSensitivity` to the sum, as it does to the mouse in
keyboard mode.

## Tuning log

With `bTuningLog=1`, the look hook also passes each gamepad-mode frame to the tuning
log. That logs the dots per 360 worked out from the settings, and measures them
from the player's heading ("Look heading read") on each full turn made with the
mouse alone.

## The map, while it is open

With `bMapMouse=1`, two hooks sit in the map menu's input handler ("Map hook
sites"), which only runs its stick code in gamepad mode and while the map is the
active menu.

- **The pan hook** comes after the stick's dead zone. It turns the mouse counts
  into the stick's units and adds them, so the game moves the map, stops it at the
  edges and highlights the marker under the crosshair as it does for the stick.
- **Clicks** are read there too. Left makes the call the game makes for A, right
  the one it makes for the right mouse button in keyboard mode.
- **The result hook** keeps mouse movement from counting as "input used". The
  game ignores all buttons in such a frame, and a gyro moves in almost every one.

The game calls the handler twice in most frames. The mouse is added in the first
call; after a mouse move the second skips the pan code ("Menu gamepad dispatch").
