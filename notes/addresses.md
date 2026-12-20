# Addresses, offsets and signatures

Every memory address, struct offset and function signature the plugin uses has an
entry here. Nothing goes into `src/` without one.

All entries are for `Fallout3.exe` 1.7.0.3. Record the hash of the analysed exe
here before adding the first entry:

- Exe SHA-256: _not recorded yet_
- Image base: _not recorded yet_

## Status

- **unverified**: a lead, or a reading of the code that nothing has confirmed.
- **verified**: confirmed in the 1.7.0.3 exe by disassembly or a runtime log line
  that is quoted in the entry. A match in FOSE or xNVSE source is not enough.

## Entry format

Copy this block. Group entries under one `##` section per question.

```markdown
### <name>

- Kind: address | offset | signature
- Value: <virtual address, offset with its struct, or full signature with calling convention>
- Status: unverified | verified
- Found: <YYYY-MM-DD>, <tool or method>
- Evidence: <disassembly with addresses, cross-reference, or log line, quoted>
- Lead: <vendor file:line, if one pointed here>
- Open: <what is still unknown>
```

# Findings

None yet.
