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
2. Start the game, remove the window's title bar, and go to the
   [starting spot](#the-starting-spot). The take was written for that spot, so
   change `TURNS`, `AIMING` and `FIRING` in `take.py` for another.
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

## The starting spot

The take starts on a road in the Capital Wasteland, facing south, at 9:24 in the
morning. The console gets you there from any save, indoors or out. These commands
change your character and the time of day, so don't save over a game you care
about.

1. In Settings, Controls, turn **360 Controller** off. The console key does
   nothing while it is on.
2. Open the console with `~` and go to the area. This closes the console:

   ```
   cow Wasteland -4 6
   ```

3. Open the console again and enter these one at a time:

   ```
   player.setpos x -13424.26
   player.setpos y 26742.70
   player.setpos z 12119.71
   player.setangle x 1.07
   player.setangle z 177.29
   player.additem 0001FFEC 1
   player.additem 00004240 172
   player.equipitem 0001FFEC
   set gamehour to 9.41
   fw 00064609
   ```

4. Close the console and turn **360 Controller** back on.

| ID | What it is |
| --- | --- |
| `0001FFEC` | Assault Rifle. Skip the `additem` if you already have one |
| `00004240` | 5.56mm Round. 172 gives the 24/148 in the clip if you had none |
| `00064609` | The `WastelandClear` weather |

If the game says you are overencumbered, drop something: you walk slower, and the
take ends up in a different place. Walking speed can also differ between
characters, so the shots may need small changes in `TURNS`.

The aim also depends on `fMouseSensitivity=0.0020` in `FalloutPrefs.ini`, and on
`fMouseScaleX=1.0`, `fMouseScaleY=1.0` and `bMouseIgnoreZoom=1` in
`fo3_mixed_input.ini`.
