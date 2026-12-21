# Decisions

## Target exe 1.7.0.3, not the installed 1.7.0.4 (2026-12-20)

The Steam copy reports file version 1.7.0.4. FOSE supports releases up to 1.7.0.3,
and https://fose.silverlock.org recommends a downgrader for 1.7.0.4. Its link goes
to https://www.nexusmods.com/fallout3/mods/24913.

- SHA-256 of the installed 1.7.0.4 exe:
  `c3f97c2255fa041a851c17cf372d69aaadd8694e2dc4230ba556001bbfbd2f3e`
- The development copy was downgraded with the Fallout Anniversary Patcher. The
  exe it produced is not byte-identical to stock 1.7.0.3 (it adds a FOSE loader
  stub); its hash is in `notes/addresses.md`.
- A Steam update or file verification may restore 1.7.0.4.
- The German no-gore build of 1.7.0.3 (`0x01070031`) has different addresses in
  FOSE's source, so the plugin rejects it.

## clang-cl with xwin (2026-12-20)

Builds on Linux to the MSVC ABI without a Windows VM. xwin downloads Microsoft's
headers and libraries, which have their own license, so they stay out of git. xwin
omits the debug CRT, so local builds are RelWithDebInfo. The CRT is static so the
Proton prefix needs no redistributable.

## Reference sources (2026-12-20)

- FOSE: v1.3 beta 2 archive linked from https://fose.silverlock.org, which includes
  source. No official FOSE Git repository was found. SHA-256 is pinned in
  `scripts/fetch-vendor.sh`.
- xNVSE: https://github.com/xNVSE/NVSE, pinned to a commit in the same script. GitHub
  shows it as a non-fork owned by the xNVSE organization, with current releases. Its
  readme links to the Nexus page (newvegas/mods/67883), which credits the xNVSE team.
- FOSE's readme asks people to contact the authors before releasing a modified FOSE
  and suggests writing a plugin instead. Neither source is copied into this repo,
  apart from the plugin ABI declarations in `src/fose_api.h`.

## CI on real MSVC (2026-12-20)

The workflow uses a Windows runner. It avoids downloading the SDK through xwin and
catches code that clang-cl accepts and MSVC does not.

## Add the mouse where the look paths meet (2026-12-20)

The plugin hooks the point where the look code's stick and mouse paths meet,
and adds the mouse there in gamepad mode. Making the look code think it
is in keyboard mode would also stop the right stick from turning the camera.

The mouse is scaled by two INI factors, one for X and one for Y (two rather
than one, for gyro setups that feel uneven). The counts are raw: no frame
time or look-speed scaling, which the stick path has and the mouse doesn't need.
The second look branch, which drops vertical look in gamepad mode
(hold-to-orbit), is left alone on purpose: it only matters while the view
button is held.

## Invert-Y flips the mouse too (2026-12-20)

After the first in-game test, the game's invert-Y was kept applying to both the
stick and the mouse, as it does to the mouse in keyboard mode. To
invert only one of them, set a negative `fMouseScaleY` (or invert the gyro in
Steam Input).

## Leave the stick's rounding alone (2026-12-20)

The game cuts the stick's turn to a whole number every frame and loses the rest,
so a slightly pushed stick turns slower than its settings say ("Stick scaling" in
`notes/addresses.md`). The plugin could carry the rest over, as it does for the
mouse, but this is the game's own behaviour, and changing how the stick feels is
outside this mod's scope.

## Input code the plugin does not use stays undocumented (2026-12-20)

Everything the plugin relies on has an entry with evidence in
`notes/addresses.md`. The input code around it does not need one: the other
callers of the XInput imports, the mouse axis getter, `IsGamepadMode` and the
input poll, the joystick fields, and the INI name of the 360 Controller option.
Their `Open` lines stay as they are.

## Mouse on the Pip-Boy map (2026-12-21)

Optional and off by default, so menus stay controller-driven unless the player
asks for more.

- Moving the mouse moves the view, with no button held. That suits gyro and
  trackpads, needs no cursor, and leaves the left button for fast travel. The
  crosshair in the middle of the map picks the target, as with the stick.
- The view moves the way the mouse does, like the right stick. The first version
  dragged the map instead, as the mouse does in keyboard mode, and that felt
  inverted in game. A negative `fMapMouseScale` brings it back.
- The clicks reuse the game's own calls for A and for the right mouse button, so
  its checks and questions stay in place. Those questions are answered with the
  gamepad: no other menu takes the mouse.
- A mouse cursor for all menus was left out. It may be possible ("Cursor active
  byte" in `notes/addresses.md`) but touches far more of the game.
