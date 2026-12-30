# Demo clip

These scripts made `docs/media/demo.gif`, the clip at the top of the main README.
They play a scripted take in the real game, record it, and draw the controller
overlay afterwards from the input log.

The input goes through Steam's virtual gamepad and the Steam Controller's mouse
device, so the game and the plugin see what Steam Input would send. No gyro is
involved: the tilt in the overlay is worked out from the mouse movement and
slightly exaggerated.

Written for one setup: KDE Plasma on Wayland, a 2560x1440 screen, a Steam
Controller. Needs `gpu-screen-recorder`, `gifski`, `ffmpeg`, `qdbus6` and Python with
`evdev`, `pycairo`, `pillow` and `numpy`.

1. Back up the saves and settings. Set `bFull Screen=0` in `FalloutPrefs.ini`:
   in fullscreen, the picture did not come back after the game was minimised.
2. Start the game, remove the window's title bar, and load a save. The take was
   written for one spot on a road, so change `TURNS`, `AIMING` and
   `FIRING` in `take.py` for another.
3. `./take.py NAME` records the take. It stops if the game loses focus.
4. `./sync.py NAME` measures how far the picture trails the input. If it
   isn't 8 frames, change `LAG` in `overlay.py`. It looks at a stretch where
   only the mouse turns the camera.
5. `./overlay.py NAME` draws the overlay.
6. `./encode.sh NAME` makes the GIF and the full-quality video.

Everything lands in `build/demo` (`DEMO_DIR` overrides it). `DEMO_MONITOR` sets
the screen to record. The controller turns itself off after about 16 minutes
without input, and Steam's virtual gamepad goes with it.

`game_input.py` sends the input and `recording.py` reads and writes the input log.
The two `.js` files are KWin scripts: one brings the game to the front, the other
reports which window has focus.
