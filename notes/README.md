# Developer notes

How the plugin was worked out, for anyone who wants to change it or to reuse
the findings in another Fallout 3 mod. Players don't need any of this: see the
README at the repo root and `docs/steam-input.md`.

| File | What it holds |
| --- | --- |
| `architecture.md` | What each source file does, and what the plugin does at startup and every frame |
| `addresses.md` | Every address, struct offset and function signature in `Fallout3.exe` 1.7.0.3 the plugin relies on, each with its evidence (disassembly, cross-references or a runtime log line) and a status of verified or unverified |
| `learning-path.md` | A guided tour for someone who did not do the reverse engineering: ten steps to redo in Ghidra, each with a question and a hidden answer |
| `decisions.md` | Design and tooling decisions, and why |
| `status.md` | Where the work stands, known limits and how to test in game |
| `xnvse-input-headers.md` | Where to look in the FOSE and xNVSE sources for input-related structs. Leads, not evidence |

Addresses in `addresses.md` are for the 1.7.0.3 exe only; its hash is at the top
of the file. Values from FOSE or xNVSE source count as leads until checked
against the exe.
