# Setting up Steam Input for gyro and flick stick

With this plugin, Fallout 3 stays in gamepad mode and also turns the camera with
mouse movement. Steam Input can then send a virtual controller for buttons,
movement and menus, plus mouse movement for gyro aiming and flick stick, at the
same time.

For gyro and flick stick to turn the camera by the right amount, Steam has to
know how many mouse counts turn the camera one full circle. Steam calls this
**Pixels Per 360°**; it is often called dots per 360. This guide works out that
number and sets Steam up with it.

## 1. Before you start

- The plugin is installed: `fo3_mixed_input.dll` and `fo3_mixed_input.ini` are
  in `Data/FOSE/Plugins`. It needs FOSE and exe 1.7.0.3 (see `notes/decisions.md`).
- In the game's settings, the **360 Controller** option is on.
- Steam Input is on for Fallout 3 (the default for a Steam controller under
  Proton), so the game sees a controller.

### On Linux: turn off pointer acceleration for Steam's mouse

The desktop can accelerate the mouse movement Steam sends, before the game sees
it. Then a fast flick or gyro sweep turns further than a slow one, and no single
number is right. On KDE Plasma (tested on 2026-12-20):

1. Open System Settings, Mouse.
2. In the device list, pick each device that belongs to Steam or the
   controller. On the test machine they were "Valve Software Steam Controller
   Puck" and "libvirtualhid Mouse"; the names depend on the controller.
3. Set **Acceleration profile** to **Flat** for each.

Your own mouse keeps whatever you set for it. Other desktops have the same
setting for each device under another name (libinput's "flat" profile).

## 2. Work out your number

The plugin's default settings make every turn take the same number of counts,
with every weapon, aiming or not:

```
Pixels Per 360° = 6.2832 / (fMouseScaleX × fMouseSensitivity)
```

6.2832 is a full circle in radians, the unit the game turns in.

- `fMouseScaleX` is in `fo3_mixed_input.ini` (default 1.0).
- `fMouseSensitivity` is the game's mouse sensitivity setting. With 0.002 (the
  value on the test machine) and `fMouseScaleX=1.0`, the number is **3142**.

To read your own value instead of working it out, use the tuning log:

1. In `fo3_mixed_input.ini`, set `bTuningLog=1` under `[Debug]`.
2. Start the game and load a save. In first person, move the mouse or gyro.
3. Open `Data/FOSE/Plugins/fo3_mixed_input.log`. The `tuning: first frame` line
   ends with `computed <number> dots per 360`. That is your number.

The number changes whenever you change the game's mouse sensitivity or
`fMouseScaleX`.

## 3. Set up the controller layout in Steam

Open the controller settings for Fallout 3 in Steam (Steam's menus move between
versions, so names below may differ slightly):

1. Keep buttons, the left stick and triggers as gamepad outputs, so menus and
   movement work as usual.
2. **Gyro**: set it to **Gyro To Mouse**, the gyro mode that outputs mouse
   movement. Add an activator (for example a held trigger or touch on a grip)
   if you only want gyro while aiming.
3. **Right stick**, either way:
   - **Flick Stick**: also outputs mouse movement. Pushing the stick turns the
     camera to face that direction, and rotating it turns smoothly.
   - Or keep it as the gamepad's right stick. The plugin adds the mouse to the
     stick, so stick and gyro work together.
4. Set **Pixels Per 360°** to your number from step 2. Flick Stick and Gyro To
   Mouse share this setting.
5. For gyro, the sensitivity is a multiplier on top: at 1x, turning the
   controller a full circle turns the camera a full circle. Raise it to turn
   further for the same motion.

## 4. Check it

- **Flick stick:** flick the stick straight back. The camera should turn exactly
  180°. Flick sideways for 90°.
- **Gyro at 1x:** turn the controller a full circle; the camera should turn one
  full circle.
- **With the tuning log on:** turn full circles with the right stick still.
  Each full circle writes a `tuning: full turn` line. Its measured number should
  match the computed one. Try it aiming with a few weapons too.

When it is right, set `bTuningLog=0` again.

## Troubleshooting

| What you see | Cause and fix |
| ------------ | ------------- |
| Fast flicks or sweeps turn further than slow ones | Pointer acceleration: see "On Linux" above |
| Turns are right unaimed but short while aiming | `bMouseIgnoreZoom` is 0; set it to 1 |
| Every turn is off by the same factor | Pixels Per 360° does not match your settings; read it again from the tuning log |
| Mouse or gyro does nothing | The plugin did not load or the hook failed; read `fo3_mixed_input.log` |
| Menus don't react to the mouse | Expected: menus stay controller-driven |

## Plugin settings

All in `fo3_mixed_input.ini`, read when the game starts.

| Key | Section | Default | Meaning |
| --- | ------- | ------- | ------- |
| `fMouseScaleX` | `Look` | 1.0 | Multiplies horizontal mouse movement. Changes the number |
| `fMouseScaleY` | `Look` | 1.0 | Multiplies vertical mouse movement. Negative flips it for the mouse only |
| `bMouseIgnoreZoom` | `Look` | 1 | 1: aiming down the sights does not slow the mouse, so one number fits every weapon. 0: it slows the mouse by the zoom, as in keyboard mode |
| `bTuningLog` | `Debug` | 0 | 1: writes your number, and a measurement of each full turn, to the log |

With `bMouseIgnoreZoom=0` the number differs per zoom level, so flick stick is
exact only when not aiming.
