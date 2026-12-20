# Addresses, offsets and signatures

Every memory address, struct offset and function signature the plugin uses has an
entry here. Nothing goes into `src/` without one.

All entries are for `Fallout3.exe` 1.7.0.3. Record the hash of the analysed exe
here before adding the first entry:

- Exe SHA-256: `03cf5ada02fcf789fcf4639e05127d545ff3f69363b926709b8f0c3f8ad29107`
  (15,038,976 bytes, PE TimeDateStamp `0x4A40F18B`). Recorded 2026-12-20 with
  `sha256sum` and `pefile`.
- Image base: `0x00400000`. `DllCharacteristics` is `0x0`, so no ASLR: the
  addresses below hold at runtime.

This is not the stock exe. The downgrade left a loader stub in it: an extra
section `.code q` at `0x0136B000` (0x1000 bytes, RX) is the entry point. It loads
FOSE and then jumps to the original entry point at `0x00C05FCF`:

```
0136b000  pusha
0136b001  push   0x136b020            ; "fose_1_7.dll"
0136b006  call   DWORD PTR ds:0xd9b0f0 ; KERNEL32.dll!LoadLibraryA (IAT)
0136b00c  popa
0136b00d  jmp    0xc05fcf
```

`.text` (`0x00401000`, size `0x9995FD`) has entropy 6.57, so it is plain code, not
packed. The backup of 1.7.0.4 in the game folder hashes to
`c3f97c2255fa041a851c17cf372d69aaadd8694e2dc4230ba556001bbfbd2f3e`. Nothing has
compared this exe's `.text` against a stock 1.7.0.3 one.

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
