# Addresses, offsets and signatures

Every memory address, struct offset and function signature the plugin uses has an
entry here. Nothing goes into `src/` without one.

All entries are for `Fallout3.exe` 1.7.0.3. Record the hash of the analysed exe
here before adding the first entry:

- Exe SHA-256: `03cf5ada02fcf789fcf4639e05127d545ff3f69363b926709b8f0c3f8ad29107`
  (15,038,976 bytes, PE TimeDateStamp `0x4A40F18B`). Recorded 2026-12-20 with
  `sha256sum` and `pefile`.
- Image base: `0x00400000`. `DllCharacteristics` is `0x0`, so no ASLR: the
  addresses below hold at runtime. Confirmed at runtime on 2026-12-20: `fose.log`
  prints `imagebase = 00400000`, and the plugin log prints
  `exe file version: 1.7.0.3` and `runtime version: 0x01070030`.

This is not the stock exe. It is the exe as the Fallout Anniversary Patcher
leaves it, which the user ran to downgrade from 1.7.0.4 (the user said so on
2026-12-20). The patcher's `Patcher.exe` and `xdelta3.exe` are in the game
folder. The result has a loader stub: an extra section `.code q` at `0x0136B000`
(0x1000 bytes, RX) is the entry point. It loads FOSE and then jumps to the
original entry point at `0x00C05FCF`:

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

## Input imports and their callers

Method for this section: import table read with `pefile` and REA
`inspect_pe_imports`. Call sites found two ways that agree: a grep of a linear
`objdump -d` of `.text`, and REA `xrefs` (Ghidra 12.2, default analysis). Both
find direct references only. A call through a register loaded from the IAT would
be missed, but neither found any `mov` that reads these IAT slots.

### DirectInput8Create IAT slot

- Kind: address
- Value: `0x00D9B02C`, the IAT slot of `DINPUT8.dll!DirectInput8Create` (the only import from `DINPUT8.dll`)
- Status: verified
- Found: 2026-12-20, `pefile` import table
- Evidence: `DINPUT8.dll DirectInput8Create IAT VA 0xd9b02c`. The only code reference is the thunk: `c21cb0: jmp DWORD PTR ds:0xd9b02c`
- Lead: `vendor/fose/src/fose/fose/Hooks_DirectInput8Create.cpp:367` uses `thunkAddress = 0x00D9B02C` for 1.7 and overwrites it, so at runtime this slot points at FOSE's wrapper, not dinput8
- Open: nothing

### DirectInput8Create thunk

- Kind: address
- Value: `0x00C21CB0`, `jmp [0x00D9B02C]`
- Status: verified
- Found: 2026-12-20, objdump, REA `xrefs`
- Evidence: `c21cb0: jmp DWORD PTR ds:0xd9b02c`. REA `xrefs 0xc21cb0` → `["0xbe9eda"]`; objdump finds the same single caller
- Open: nothing

### DirectInput8Create call site

- Kind: address
- Value: `0x00BE9EDA`, the game's only call to `DirectInput8Create`, inside the function at `0x00BE9E80`
- Status: verified
- Found: 2026-12-20, objdump, REA `resolve_containing_procedure` (Ghidra body `0xbe9e80`–`0xbea250`, 977 bytes)
- Evidence:
  ```
  be9eb2  mov    eax,DWORD PTR [esp+0x5c]   ; hinst, a stack argument
  be9eb6  mov    esi,ecx                    ; this
  be9eb8  xor    ebx,ebx
  be9eba  push   ebx                        ; punkOuter = NULL
  be9ebb  lea    ebp,[esi+0x8]
  be9ebe  push   ebp                        ; ppvOut = this+0x8
  be9ebf  push   0xeb9a44                   ; riidltf
  be9ec4  push   0x800                      ; dwVersion = DIRECTINPUT_VERSION 0x0800
  be9ec9  push   eax                        ; hinst
  be9eca  mov    DWORD PTR [esi+0x18f4],ebx
  be9ed0  mov    DWORD PTR [esi+0x4],ebx
  be9ed3  mov    WORD PTR [esi+0x1b92],bx
  be9eda  call   0xc21cb0                   ; DirectInput8Create thunk
  ```
  Argument order follows the SDK declaration (`.toolchain/winsdk/sdk/include/um/dinput.h:2697`): `DirectInput8Create(HINSTANCE hinst, DWORD dwVersion, REFIID riidltf, LPVOID *ppvOut, LPUNKNOWN punkOuter)`. The 16 bytes at `0x00EB9A44` are `308079bf3a48a24daa995d64ed369700`, which is `IID_IDirectInput8A` `{BF798030-483A-4DA2-AA99-5D64ED369700}` (`dinput.h:78`)
- Open: the function at `0x00BE9E80` gets `this` in `ecx`, so it is likely a `__thiscall` init of the input-globals object, with `IDirectInput8A*` at `this+0x08`. That fits FOSE's `OSInputGlobals` (`vendor/fose/src/fose/fose/GameOSDepend.h:88`, `unk0008 // IDirectInput8* ?`) and FOSE's global pointer `0x011795C4` (`GameOSDepend.cpp:29`), but neither has been checked here. Its callers, its full signature, and the flag byte it tests next (`be9edf: cmp BYTE PTR ds:0x11795cc,0x1`) are also unchecked

### XInput imports

- Kind: address
- Value: `XINPUT1_3.dll` is imported by ordinal only. Ordinal 2, `XInputGetState`: IAT slot `0x00D9B368`, thunk `0x007F3746`. Ordinal 3, `XInputSetState`: IAT slot `0x00D9B364`, thunk `0x00C21CE0`
- Status: verified
- Found: 2026-12-20, `pefile`, objdump, REA `xrefs`
- Evidence: `XINPUT1_3.dll ord3 IAT VA 0xd9b364`, `XINPUT1_3.dll ord2 IAT VA 0xd9b368`. Thunks: `7f3746: jmp DWORD PTR ds:0xd9b368`, `c21ce0: jmp DWORD PTR ds:0xd9b364`. Ordinal names come from the export table of the `xinput1_3.dll` the game loads under Proton (`compatdata/22370/pfx/drive_c/windows/syswow64/xinput1_3.dll`, Wine's build): `2 XInputGetState`, `3 XInputSetState`
- Open: Microsoft's own `xinput1_3.dll` was not checked for the same ordinals. The game runs only under Proton here, so Wine's table is the one that applies

### XInputGetState callers

- Kind: address
- Value: five call sites of the `0x007F3746` thunk: `0x00627691`, `0x00629B2C`, `0x0067F9EA`, `0x006F3E75`, `0x00BE9007`
- Status: verified
- Found: 2026-12-20, objdump, REA `xrefs`
- Evidence: REA `xrefs 0x7f3746` → `["0x627691","0x629b2c","0x67f9ea","0x6f3e75","0xbe9007"]`. objdump: `627691: call 0x7f3746`, `629b2c: call 0x7f3746`, `67f9ea: call 0x7f3746`, `6f3e75: call 0x7f3746`, `be9007: call 0x7f3746`
- Open: what each one does. `0x00BE9007` sits next to the DirectInput code at `0x00BE9E80`, so it is probably the main gamepad poll. The four in `0x006xxxxx` are not yet identified

### XInputSetState callers

- Kind: address
- Value: four call sites of the `0x00C21CE0` thunk: `0x00BE9DF8`, `0x00BE9E37`, `0x00BE9E75`, `0x00BEA5EE`
- Status: verified
- Found: 2026-12-20, objdump, REA `xrefs`
- Evidence: REA `xrefs 0xc21ce0` → `["0xbe9df8","0xbe9e37","0xbe9e75","0xbea5ee"]`. objdump: `be9df8: call 0xc21ce0`, `be9e37: call 0xc21ce0`, `be9e75: call 0xc21ce0`, `bea5ee: call 0xc21ce0`
- Open: these set rumble, so they matter less to this plugin. Recorded only to map the input code around `0x00BE9xxx`
