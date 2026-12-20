---
name: re-notes
description: Record a reverse-engineering finding with its evidence in notes/addresses.md. Use whenever a memory address, struct offset or function signature is found, confirmed, corrected or about to be used in code.
---

1. Read `notes/addresses.md` and follow its entry format. Update an existing entry
   instead of adding a second one.
2. Confirm the finding comes from the 1.7.0.3 exe whose SHA-256 is recorded at the
   top of that file. If no hash is recorded, record it first.
3. Quote the evidence itself: the disassembly lines with their addresses, the
   cross-reference, or the log line. A description of evidence is not evidence.
4. Set the status:
   - `verified` only if the quoted evidence confirms the value in the 1.7.0.3 exe.
   - `unverified` for everything else, including values from `vendor/` or from
     memory, and anything inferred from New Vegas.
5. Fill in `Open` with what is still unknown.
6. If a finding turns out wrong, correct the entry and say what disproved it.
7. Commit the note on its own, before any code that uses the value.
