# Fallout 3 Mixed Input

Gyro and flick stick aiming for Fallout 3 with a controller.

[![Fallout 3 played with a controller: the sticks move and look, then mouse movement alone aims at three targets](docs/media/demo.gif)](https://github.com/admlvntv/fo3-mixed-input/releases/download/v1.1.0/demo-1080p60.mp4)

*Scripted input. Overlay shows the inputs sent to the game.*

Fallout 3 reads either a controller or a mouse, never both at once: in gamepad
mode it ignores the mouse. Steam Input can send a virtual controller and mouse
movement (gyro, flick stick, trackpad) at the same time, but the game only
listens to one of them.

This [FOSE](https://fose.silverlock.org) plugin keeps the game in gamepad mode
and adds mouse movement to the right stick's camera look. You get controller
buttons, prompts and menus, with gyro or flick stick for aiming.

- The right stick and the mouse turn the camera together.
- Aiming down the sights doesn't slow the mouse (optional), so one Steam
  "Pixels Per 360°" value is right for every weapon, scoped or not.
- Menus stay controller-driven and don't move the camera behind them.
- The Pip-Boy map can also take the mouse (optional, off by default): move it
  to look around the map, left click to fast travel, right click to set the marker.
- The game's invert-Y and mouse sensitivity apply to the mouse too.
- A tuning log measures the dots per 360 for you.

## Requirements

- **Fallout 3, exe version 1.7.0.3.** FOSE supports nothing newer. The current
  Steam release is 1.7.0.4, which you need to downgrade. FOSE's site recommends
  a downgrader. This plugin was developed on an exe downgraded with the Fallout
  Anniversary Patcher. A Steam update or a file check can put 1.7.0.4 back.
- **[FOSE](https://fose.silverlock.org) v1.3 beta 2.**
- A controller with a gyro or trackpad, set up in **Steam Input**.

Tested under Proton on Linux. The plugin is a normal Windows DLL, so it should
also work on Windows, but nobody has tested that yet.

## Install

1. Download the zip from
   [Nexus Mods](https://www.nexusmods.com/fallout3/mods/27910) or the
   [latest GitHub release](https://github.com/admlvntv/fo3-mixed-input/releases/latest).
2. Extract it into the Fallout 3 folder (the one with `Fallout3.exe`), or
   install it with a mod manager. It contains
   `Data/FOSE/Plugins/fo3_mixed_input.dll` and `fo3_mixed_input.ini`.
3. In the game's settings, turn the **360 Controller** option on.
4. Set up Steam Input: see **[docs/steam-input.md](docs/steam-input.md)**.

To check it loaded, open `Data/FOSE/Plugins/fo3_mixed_input.log`. It should
have `query: ok`, `look hook: installed at ...` and `load: ok`.

## Settings

All settings are in `Data/FOSE/Plugins/fo3_mixed_input.ini`. The game reads them
once, at startup.

| Key | Section | Default | Meaning |
| --- | ------- | ------- | ------- |
| `fMouseScaleX` | `Look` | 1.0 | Multiplies horizontal mouse movement. 0 turns it off |
| `fMouseScaleY` | `Look` | 1.0 | Multiplies vertical mouse movement. A negative value flips it for the mouse only |
| `bMouseIgnoreZoom` | `Look` | 1 | 1: aiming down the sights doesn't slow the mouse. 0: it does, as in keyboard mode |
| `bMapMouse` | `Map` | 0 | 1: the mouse also controls the Pip-Boy's local and world map. Moving it moves the view over the map (no button held), left click fast travels to the place under the crosshair, right click sets the marker there |
| `fMapMouseScale` | `Map` | 1.0 | How far the view moves per mouse count. A negative value drags the map instead |
| `bTuningLog` | `Debug` | 0 | 1: writes the dots per 360 to the log, worked out from the settings and measured on each full turn |

With the defaults, Steam's **Pixels Per 360°** is
`6.2832 / (fMouseScaleX × fMouseSensitivity)`, where `fMouseSensitivity` is the
game's mouse sensitivity. The [setup guide](docs/steam-input.md) explains this
and how to read the number from the tuning log.

## Troubleshooting

- **Nothing happens.** Read `fo3_mixed_input.log`. `unsupported runtime` means
  the exe isn't 1.7.0.3. No log at all means FOSE didn't load the plugin:
  check that FOSE is installed and that the game starts with it.
- **Fast flicks turn further than slow ones (Linux).** The desktop is
  accelerating Steam's virtual mouse. See the guide.
- More in the guide's [troubleshooting table](docs/steam-input.md#troubleshooting).

## Building from source

The plugin is 32-bit C++17 for the MSVC ABI, built with CMake.

**On Windows**, with Visual Studio's C++ tools:

```sh
cmake -S . -B build -A Win32
cmake --build build --config RelWithDebInfo
```

**On Linux**, with `clang-cl` and `lld-link`. The scripts download Microsoft's
CRT and Windows SDK through [xwin](https://github.com/Jake-Shadle/xwin), so you
have to accept Microsoft's license:

```sh
scripts/setup-toolchain.sh --accept-license  # once: MSVC CRT + Windows SDK
scripts/build.sh                             # build/fo3_mixed_input.dll
FO3_DIR=/path/to/Fallout3 scripts/deploy.sh  # copy into Data/FOSE/Plugins
```

`scripts/fetch-vendor.sh` downloads the FOSE and xNVSE sources that the
reverse-engineering notes refer to. You don't need them to build.

GitHub Actions builds every pull request with MSVC. Pushing a `v*` tag publishes
a release.

## How it works

The plugin patches a single instruction in the player's look code, at the point
where the stick and mouse paths meet. In gamepad mode it adds the mouse's
movement there. With `bMapMouse=1` it also patches two places in the map menu's
stick code. Before it patches anything, the plugin checks that the bytes
are exactly what it expects. If they differ, it logs that and leaves the game
alone.

The [developer notes](notes/README.md) cover how the plugin runs and why it was
built this way. They also list every address it relies on, with the
disassembly or runtime evidence for each.

## Credits

- [FOSE](https://fose.silverlock.org) by Ian Patterson, Stephen Abel and Paul
  Connelly. `src/fose_api.h` transcribes the part of its plugin API this plugin
  uses.
- [xNVSE](https://github.com/xNVSE/NVSE): its New Vegas sources were used as a
  reference while reverse engineering.

## About this project

I also made this project to learn the basics of agentic workflows and coding
with LLMs. The code, the reverse engineering and the notes were originally
written with [Claude Code](https://claude.com/claude-code). I set the rules,
made the design decisions and tested in game, and every change reached `main`
through a pull request I merged. `CLAUDE.md` and `.claude/` hold the
instructions and tooling the agent worked with. They include the rule that every
address must be backed by evidence in `notes/addresses.md`, and the
one-branch-per-session, pull-request-only workflow.

I am now redoing the reverse engineering on my own in Ghidra, to understand it
and check it. This is in progress.

## License

[MIT](LICENSE). Fallout 3 is © Bethesda Softworks. This project is not
affiliated with or endorsed by Bethesda.
