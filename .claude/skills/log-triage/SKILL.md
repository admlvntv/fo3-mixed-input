---
name: log-triage
description: Read the plugin log after a test run and summarize what fired and what did not. Use when the user says they ran the game, reports a crash, or asks what the log says.
---

The log is `Data/FOSE/Plugins/fo3_mixed_input.log` in the game folder. The game
folder is in `.fo3-dir` in the repo root; `FO3_DIR` overrides it.

1. Check the log's modification time against the test run. An old log says nothing
   about this run.
2. Read it and compare it with the messages `src/` can write. Report:
   - exe file version, FOSE version and runtime version
   - whether `query` and `load` succeeded
   - which later messages appeared, and the last line written
   - expected messages that are missing
3. If there is no log, the plugin was not queried. Check, in order: the DLL is in
   the plugins folder, the exe is 1.7.0.3, `fose_1_7.dll` is in the game folder, and
   any `fose*.log` in the game folder for this plugin's name.
4. Keep what the log shows separate from what you infer. If a line confirms an entry
   in `notes/addresses.md`, use the `re-notes` skill to record it.
