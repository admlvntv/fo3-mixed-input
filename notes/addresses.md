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

## Input globals object

Method for this section: a linear `objdump -d -M intel` of `.text`, grepped for
the addresses. Vtable slots and struct layouts are checked against the Windows
SDK headers in `.toolchain/winsdk/sdk/include/um/` (`dinput.h`, `Xinput.h`).

### g_OSInputGlobals

- Kind: address
- Value: `0x011795C4`, a global `OSInputGlobals*` (in `.data` past the raw data, so zero at load). The object is 0x1C04 bytes
- Status: verified
- Found: 2026-12-20, objdump
- Evidence: the only writes are in `0x006E4F40` (create) and at `0x006E88FD`. The create function frees the old object, allocates 0x1C04 bytes, runs the constructor and stores the result:
  ```
  6e4f62  mov    ecx,DWORD PTR ds:0x11795c4
  6e4f68  test   ecx,ecx
  6e4f6a  je     0x6e4f7e
  6e4f6c  mov    esi,ecx
  6e4f6e  call   0xbea260                   ; destructor?
  6e4f73  push   esi
  6e4f74  mov    ecx,0x1090a78              ; heap
  6e4f79  call   0x86ba60                   ; free
  6e4f7e  push   0x1c04
  6e4f83  mov    ecx,0x1090a78
  6e4f88  call   0x86b930                   ; alloc
  ...
  6e4f9d  mov    ecx,DWORD PTR [esp+0x1c]   ; the create function's argument
  6e4fa1  push   ecx
  6e4fa2  mov    ecx,eax                    ; this = new block
  6e4fa4  call   0xbe9e80                   ; constructor
  6e4fa9  jmp    0x6e4fad
  6e4fab  xor    eax,eax
  6e4fad  mov    ds:0x11795c4,eax
  ```
  29 instructions in `.text` reference `0x11795C4`
- Lead: `vendor/fose/src/fose/fose/GameOSDepend.cpp:29` (`g_OSInputGlobals` for 1.7), `GameOSDepend.h:126` (`sizeof == 0x1C04` for 1.1.35 and later). Both match
- Open: nothing. The other write is a teardown that frees the object and stores NULL: `6e88c0: mov ecx,[0x11795c4]`, `6e88c6: xor edi,edi`, `6e88e0: call 0xbea260`, `6e88eb: call 0x86ba60`, `6e88fd: mov [0x11795c4],edi`

### OSInputGlobals constructor

- Kind: signature
- Value: `0x00BE9E80`, `OSInputGlobals* __thiscall OSInputGlobals::OSInputGlobals(HINSTANCE hinst)`. Returns `this`, pops one stack argument
- Status: verified
- Found: 2026-12-20, objdump
- Evidence: `be9eb6: mov esi,ecx` (this), `be9eb2: mov eax,[esp+0x5c]` passed as `hinst` to `DirectInput8Create` (see "DirectInput8Create call site"), and the end:
  ```
  bea22c  mov    BYTE PTR [esi],bl          ; this+0x00 = 0
  bea22e  mov    eax,esi                    ; return this
  ...
  bea24e  ret    0x4
  ```
  Its only caller is `6e4fa4` (above). The type of the argument rests only on its use as `hinst`
- Open: nothing

### OSInputGlobals device fields

- Kind: offset
- Value: in `OSInputGlobals`: `+0x04` flags, `+0x08` `IDirectInput8A*`, `+0x2C` keyboard `IDirectInputDevice8A*`, `+0x30` mouse `IDirectInputDevice8A*`, `+0x18F4` count of DirectInput joysticks. Flag bits: `0x1` joysticks, `0x2` mouse, `0x4` keyboard, `0x8` background mouse
- Status: verified
- Found: 2026-12-20, objdump, `dinput.h`
- Evidence: in the constructor, `IDirectInput8A` vtable `+0x0C` is `CreateDevice` and `+0x10` is `EnumDevices`; device vtable `+0x18` `SetProperty`, `+0x2C` `SetDataFormat`, `+0x34` `SetCooperativeLevel` (`dinput.h`, `IDirectInputDevice8A` method order). `0xD9B298` is the IAT slot of `USER32.dll!GetActiveWindow` (`pefile`). The GUID at `0x00EB9AF4` is `612b1d6fa0d5cf11bfc7444553540000` = `GUID_SysKeyboard`, at `0x00EB9AE4` `602b1d6fa0d5cf11bfc7444553540000` = `GUID_SysMouse` (`dinput.h:117-118`). Data formats: `0x00EB9A1C` has `dwDataSize` 0x100 (keyboard), `0x00EB960C` has `dwDataSize` 0x14, the size of `DIMOUSESTATE2`.
  ```
  be9edf  cmp    BYTE PTR ds:0x11795cc,0x1  ; bUse Joystick
  be9ee6  jne    0xbe9f0c
  be9eeb  or     DWORD PTR [esi+0x4],0x1
  be9ef4  push   0x1                        ; DIEDFL_ATTACHEDONLY
  be9ef6  push   esi                        ; pvRef = this
  be9ef7  push   0xbe9900                   ; callback
  be9efc  push   ebx                        ; dwDevType = 0
  be9efd  push   eax
  be9efe  call   edx                        ; IDirectInput8::EnumDevices
  be9f00  cmp    DWORD PTR [esi+0x18f4],ebx
  be9f06  jne    0xbe9f0c
  be9f08  and    DWORD PTR [esi+0x4],0xfffffffe   ; none found: clear 0x1
  ...
  be9f1a  push   0xeb9af4                   ; GUID_SysKeyboard
  be9f23  call   eax                        ; CreateDevice
  be9f2d  or     DWORD PTR [esi+0x4],0x4
  be9f31  mov    DWORD PTR [esi+0x2c],eax
  be9f39  cmp    BYTE PTR ds:0x11795d8,0x1  ; bBackground Keyboard
  be9f42  push   0x16                       ; NONEXCLUSIVE|FOREGROUND|NOWINKEY
  ...
  be9f55  push   0x15                       ; EXCLUSIVE|FOREGROUND|NOWINKEY
  ...
  bea087  cmp    BYTE PTR ds:0x11795e4,0x1  ; bBackground Mouse
  bea08e  jne    0xbea094
  bea090  or     DWORD PTR [esi+0x4],0x8
  ...
  bea0a2  push   0xeb9ae4                   ; GUID_SysMouse
  bea0a8  call   edx                        ; CreateDevice
  bea0ac  mov    ebp,0x2
  bea0b7  or     DWORD PTR [esi+0x4],ebp
  bea0ba  mov    DWORD PTR [esi+0x30],eax
  bea0ce  test   BYTE PTR [esi+0x4],0x8
  bea0d4  push   0x6                        ; NONEXCLUSIVE|FOREGROUND
  bea0d8  push   0x5                        ; EXCLUSIVE|FOREGROUND
  bea0da  call   DWORD PTR ds:0xd9b298      ; GetActiveWindow
  bea0e7  call   edx                        ; SetCooperativeLevel
  bea0f1  push   0xeb960c                   ; mouse data format
  bea0f7  call   edx                        ; SetDataFormat
  ```
  `DISCL_*` values from `dinput.h:1230-1234`. The mouse is created whatever the control mode: nothing here checks for a gamepad
- Lead: `vendor/fose/src/fose/fose/GameOSDepend.h:16-19` names the four flag bits the same way
- Open: the callback `0x00BE9900` and the joystick array (from `+0x0C`, 4-byte stride)

### Controls settings next to g_OSInputGlobals

- Kind: address
- Value: four `Setting` objects of 0xC bytes (vtable `0x00DB8684`, value at `+0x4`, name at `+0x8`): `0x011795C8` `bUse Joystick:Controls` (default 1), `0x011795D4` `bBackground Keyboard:Controls` (default 1), `0x011795E0` `bBackground Mouse:Controls` (default 0), `0x011795EC` `fForegroundMouseMult:Controls`. So the byte `0x011795CC` the constructor tests is the value of `bUse Joystick`, `0x011795D8` of `bBackground Keyboard`, `0x011795E4` of `bBackground Mouse`
- Status: verified
- Found: 2026-12-20, objdump, `pefile` for the strings
- Evidence: static initialisers call the bool `Setting` constructor `0x0043B8A0` (`__thiscall`, args name, value):
  ```
  d85cb0  push   0x1
  d85cb2  push   0xea9494                   ; "bUse Joystick:Controls"
  d85cb7  mov    ecx,0x11795c8
  d85cbc  call   0x43b8a0
  d85cd0  push   0x1
  d85cd2  push   0xea94ac                   ; "bBackground Keyboard:Controls"
  d85cd7  mov    ecx,0x11795d4
  d85cdc  call   0x43b8a0
  d85cf0  push   0x0
  d85cf2  push   0xea94cc                   ; "bBackground Mouse:Controls"
  d85cf7  mov    ecx,0x11795e0
  d85cfc  call   0x43b8a0
  d85d1a  push   0xea94e8                   ; "fForegroundMouseMult:Controls"
  d85d1f  mov    ecx,0x11795ec
  d85d24  call   0x430ff0                   ; float Setting constructor
  ```
  and in `0x0043B8A0`: `43b8d1: mov [esi+0x8],eax` (name), `43b8d4: mov [esi+0x4],cl` (value), `43b8d9: mov DWORD PTR [esi],0xdb8684` (vtable)
- Open: `bUse Joystick` gates DirectInput joystick enumeration only. Whether it also affects XInput is unchecked: the XInput poll below does not read it. The INI loader that overwrites the defaults is not traced, and where `fForegroundMouseMult` is used is unknown
