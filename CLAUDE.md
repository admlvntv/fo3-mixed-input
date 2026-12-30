# fo3-mixed-input

A FOSE plugin (C++, 32-bit) for Fallout 3, exe 1.7.0.3. It keeps the game in
gamepad mode and adds mouse movement as a second source for the camera look
axis, so Steam Input can output a virtual controller plus mouse movement (gyro,
trackpad) at the same time. The game ignores the mouse in gamepad mode; the
plugin makes it stop ignoring it. Menus stay gamepad-driven, except that the
Pip-Boy map can take the mouse too (`bMapMouse`, off by default). Settings live
in an INI file.

## Target

- 32-bit x86, MSVC ABI (`i686-pc-windows-msvc`), static CRT, built with
  `clang-cl` and `lld-link` on Linux.
- FOSE v1.3 beta 2, runtime `0x01070030`. Steam currently ships exe 1.7.0.4, a
  different build that FOSE does not support; see `notes/decisions.md`.
- The game runs under Proton (Steam app 22370).

## Commands

```sh
scripts/setup-toolchain.sh --accept-license  # once: MSVC CRT + Windows SDK
scripts/fetch-vendor.sh                      # once: FOSE and xNVSE sources
scripts/build.sh                             # build and verify the DLL is 32-bit
scripts/deploy.sh --clear-log                # copy to Data/FOSE/Plugins, drop old log
```

`deploy.sh` reads the game path from the gitignored file `.fo3-dir` in the repo
root; `FO3_DIR` overrides it. The plugin
logs to `Data/FOSE/Plugins/fo3_mixed_input.log`. After changing the toolchain
file, delete `build/` so CMake configures again.

A hook builds after every Edit or Write under `src/`. Edits made through Bash do
not trigger it, so run `scripts/build.sh` yourself after those.

## Picking up work

Read `notes/status.md` first: it says where the work stands, the known limits,
and how to test and release. Update it at the end of every branch, in
that branch's PR. Keep project state in the repo, not in Claude's private
memory, so work can continue from any machine or session.

## Rules

- Never state a memory address, struct offset, or function signature from memory.
  Every one is written to `notes/addresses.md` with its evidence (disassembly
  snippet, cross-reference, or runtime log line) and a status of verified or
  unverified.
- Never commit game binaries or copyrighted game files.
- Make small commits, one logical change each.
- Do each piece of work on its own branch made from an up-to-date `main`, never
  on `main` itself. It reaches `main` through a GitHub pull request, and CI runs
  on pull requests and on `main`. The user merges; Claude never merges. Do not squash.
- Start every PR description with "In plain words": what was found or changed,
  for a reader who doesn't read addresses, offsets or disassembly. Repeat it in
  the chat report at the end of the branch.
- Stop and ask the user when a decision is theirs: design tradeoffs, and anything
  that needs the game running.

Values in `vendor/` are leads, not evidence. xNVSE describes a different game
(New Vegas), and FOSE marks parts of its own structs as unchecked.

## Layout

- `README.md`: for players: install, settings, building. `LICENSE`: MIT.
- `src/`: the plugin. `fose_api.h` is the ABI transcribed from FOSE's source.
- `docs/steam-input.md`: the user guide for setting up Steam Input with the plugin.
- `docs/media/demo.gif`: the README's demo clip, made with `scripts/demo/`.
- `notes/`: `README.md` (index), `status.md` (where the work stands), `addresses.md` (findings),
  `architecture.md`, `decisions.md`, `xnvse-input-headers.md` (where to look in
  `vendor/`).
- `vendor/`, `.toolchain/`, `build/`: gitignored, recreated by the scripts.
- `.github/workflows/build.yml`: compiles with real MSVC.
- `.github/workflows/release.yml`: on a `v*` tag, builds and publishes a release
  zip (DLL and INI under `Data/FOSE/Plugins`).
