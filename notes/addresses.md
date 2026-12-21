# Addresses, offsets and signatures

Every memory address, struct offset and function signature the plugin uses has an
entry here. Nothing goes into `src/` without one.

All entries are for `Fallout3.exe` 1.7.0.3, this exact file:

- Exe SHA-256: `03cf5ada02fcf789fcf4639e05127d545ff3f69363b926709b8f0c3f8ad29107`
  (15,038,976 bytes, PE TimeDateStamp `0x4A40F18B`). Recorded 2026-12-20 with
  `sha256sum` and `pefile`.
- Image base: `0x00400000`. `DllCharacteristics` is `0x0`, so no ASLR: the
  addresses below hold at runtime. Confirmed at runtime on 2026-12-20: `fose.log`
  prints `imagebase = 00400000`, and the plugin log prints
  `exe file version: 1.7.0.3` and `runtime version: 0x01070030`.

This is not the stock exe. It is the exe as the Fallout Anniversary Patcher
leaves it; the development copy was downgraded from 1.7.0.4 with it on
2026-12-20. The patcher's `Patcher.exe` and `xdelta3.exe` are in the game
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

Copy this block. Group entries under one `##` section per topic.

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

An entry can have more bullets where it needs them, such as what a value means or
a runtime check. What a reader needs to use the value goes before `Status`, proof
goes after it. When new findings change an entry, rewrite it; don't add them at
the end.

## Index

Entries in **bold** are the ones `src/` relies on. The rest map the code around
them.

**Input imports and their callers**

- [DirectInput8Create IAT slot](#directinput8create-iat-slot)
- [DirectInput8Create thunk](#directinput8create-thunk)
- [DirectInput8Create call site](#directinput8create-call-site)
- [XInput imports](#xinput-imports)
- [XInputGetState callers](#xinputgetstate-callers)
- [XInputSetState callers](#xinputsetstate-callers)

**Input globals object**

- **[g_OSInputGlobals](#g_osinputglobals)**
- [OSInputGlobals constructor](#osinputglobals-constructor)
- [OSInputGlobals device fields](#osinputglobals-device-fields)
- [Controls settings next to g_OSInputGlobals](#controls-settings-next-to-g_osinputglobals)

**Per-frame input poll**

- [OSInputGlobals poll](#osinputglobals-poll)
- **[OSInputGlobals mouse state](#osinputglobals-mouse-state)**
- [Mouse axis getter](#mouse-axis-getter)
- **[Mouse button getter](#mouse-button-getter)**
- [XInput pad state](#xinput-pad-state)
- [Stick getter](#stick-getter)

**Gamepad mode**

- **[IsGamepadMode](#isgamepadmode)**
- [Pad connected byte](#pad-connected-byte)
- [360 Controller option](#360-controller-option)

**Camera look**

- **[Look input source switch](#look-input-source-switch)**
- [Stick scaling](#stick-scaling)
- [Look frame time](#look-frame-time)
- [VATS mode](#vats-mode)
- [Look code skip flags](#look-code-skip-flags)
- **[Look rotation apply](#look-rotation-apply)**
- **[Look hook site](#look-hook-site)**
- **[Look hook floating-point state](#look-hook-floating-point-state)**
- [Hold-to-orbit look flags](#hold-to-orbit-look-flags)
- [Auto vanity mode](#auto-vanity-mode)
- [Control names](#control-names)
- [Actor fade state](#actor-fade-state)
- **[Look turn scale](#look-turn-scale)**
- **[Field of view settings](#field-of-view-settings)**
- **[SceneGraph current field of view](#scenegraph-current-field-of-view)**
- [Player field of view](#player-field-of-view)
- **[Look heading read](#look-heading-read)**
- [Actor pitch and heading](#actor-pitch-and-heading)
- **[Seated heading](#seated-heading)**

**Menus**

- [Interface manager](#interface-manager)
- **[Menu gamepad dispatch](#menu-gamepad-dispatch)**
- **[Menu button reader](#menu-button-reader)**
- [Cursor active byte](#cursor-active-byte)

**Map menu**

- **[MapMenu input handler](#mapmenu-input-handler)**
- **[MapMenu fields](#mapmenu-fields)**
- **[Map stick pan](#map-stick-pan)**
- **[Map hook sites](#map-hook-sites)**
- **[MapMenu click handler](#mapmenu-click-handler)**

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
  Argument order follows the SDK declaration (`.toolchain/winsdk/sdk/include/um/dinput.h:2697`): `DirectInput8Create(HINSTANCE hinst, DWORD dwVersion, REFIID riidltf, LPVOID *ppvOut, LPUNKNOWN punkOuter)`. The 16 bytes at `0x00EB9A44` are `308079bf3a48a24daa995d64ed369700`, which is `IID_IDirectInput8A` `{BF798030-483A-4DA2-AA99-5D64ED369700}` (`dinput.h:78`).
  From "Input globals object": `0x00BE9E80` is the `OSInputGlobals` constructor, `this+0x08` holds the `IDirectInput8A*`, and the byte `0x011795CC` is the value of the `bUse Joystick:Controls` setting
- Open: nothing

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
- Evidence: REA `xrefs 0x7f3746` → `["0x627691","0x629b2c","0x67f9ea","0x6f3e75","0xbe9007"]`. objdump: `627691: call 0x7f3746`, `629b2c: call 0x7f3746`, `67f9ea: call 0x7f3746`, `6f3e75: call 0x7f3746`, `be9007: call 0x7f3746`.
  `0x00BE9007` is in the input poll (see "OSInputGlobals poll"). `0x00627691` and `0x00629B2C` set the pad-connected byte (see "Pad connected byte")
- Open: what `0x0067F9EA` and `0x006F3E75` do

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

## Per-frame input poll

### OSInputGlobals poll

- Kind: signature
- Value: `0x00BE8FD0`, `void __thiscall OSInputGlobals::Poll()` (name ours). Reads, in order: XInput pad 0, each DirectInput joystick, the keyboard, the mouse. No stack arguments
- Status: verified
- Found: 2026-12-20, objdump, `dinput.h`, `Xinput.h`
- Evidence: device vtable `+0x1C` `Acquire`, `+0x64` `Poll`, `+0x24` `GetDeviceState` (`dinput.h`, `IDirectInputDevice8A` method order).
  ```
  be8fd0  mov    eax,ds:0x11795a0           ; copy the last XINPUT_STATE to 0x11795B0
  ...
  be8fef  push   0x11795a0                  ; pState
  be8ff4  push   0x0                        ; dwUserIndex = 0
  be9007  call   0x7f3746                   ; XInputGetState
  be900c  test   eax,eax
  be900e  jne    0xbe901b
  be9010  cmp    BYTE PTR [esi],al          ; this+0x00 == 0 ?
  be9012  mov    BYTE PTR ds:0x11795c0,0x1
  be9019  je     0xbe9022
  be901b  mov    BYTE PTR ds:0x11795c0,0x0
  ...                                       ; joysticks: GetDeviceState(0x50) for each of [esi+0x18f4]
  be9091  cmp    DWORD PTR [esi+0x2c],0x0   ; keyboard
  ...
  be90ed  push   0x100
  be90f3  call   edx                        ; GetDeviceState(256, this+0x18F8)
  be90f5  cmp    DWORD PTR [esi+0x30],0x0   ; mouse
  be90f9  je     0xbe9186
  be90ff  mov    eax,DWORD PTR [esi+0x1b24] ; copy last mouse state to +0x1B38
  ...
  be913a  mov    DWORD PTR [esi+0x1b58],eax ; = 0
  be9140  mov    DWORD PTR [esi+0x1b5c],eax ; = 0
  be9146  mov    eax,DWORD PTR [esi+0x30]
  be914f  call   eax                        ; Acquire
  be9151  test   eax,eax
  be9153  je     0xbe916d
  be9155  cmp    eax,0x1                    ; S_FALSE
  be9158  je     0xbe916d
  be915a  xor    eax,eax                    ; failed: zero the 0x14-byte state
  ...
  be916d  ...    call   edx                 ; Poll
  be9178  mov    esi,DWORD PTR [esi+0x30]
  be9180  push   edi                        ; this+0x1B24
  be9181  push   0x14                       ; sizeof(DIMOUSESTATE2)
  be9184  call   ecx                        ; GetDeviceState
  ```
  The mouse branch tests only that the device exists. It reads the mouse every frame whatever the control mode, so the game must drop the mouse later, where the state is used. Callers: `0x006198AE`, `0x006E2519`, `0x006E2558`, `0x006E444D`, `0x006E49F8` (all `call 0xbe8fd0`)
  The usual one is `0x006E444D`, in `0x006E4430`. The game's frame function `0x006EDBE0` (name ours) calls that once, right after the frame timer's update ("Look frame time"):
  ```
  6edd6b  call   0x6e4390                   ; frame timer
  6edd70  mov    ecx,edi
  6edd72  call   0x6e4430                   ; input poll
  ```
  `0x006198AE` polls in a loop that keeps the menus running ("Interface manager"). `this+0x00` is set by `SetControllerOff` (`0x00621870`, see "360 Controller option")
- Open: nothing the plugin needs. The other three callers are not looked at

### OSInputGlobals mouse state

- Kind: offset
- Value: in `OSInputGlobals`: `+0x1B24` current `DIMOUSESTATE2` (`lX` `+0x1B24`, `lY` `+0x1B28`, `lZ` `+0x1B2C`, `rgbButtons[8]` `+0x1B30`), `+0x1B38` last frame's copy. Keyboard: `+0x18F8` current 256-byte state, `+0x19F8` last
- Status: verified
- Found: 2026-12-20, objdump, `dinput.h:2004` (`DIMOUSESTATE2` = `lX`, `lY`, `lZ`, `rgbButtons[8]`, 0x14 bytes)
- Evidence: the `GetDeviceState(0x14, this+0x1B24)` call above, and the 5-dword copy from `+0x1B24` to `+0x1B38` at `be90ff`–`be9134`. Keyboard: `be909d: lea edi,[esi+0x18f8]`, `be90a3: lea eax,[esi+0x19f8]`, `be90ab: call 0xbffa60` (copy 0x100), then `GetDeviceState(0x100, edi)`.
  The values are relative deltas, not positions. The data format at `0x00EB960C` has `dwFlags` 2 (`DIDF_RELAXIS`, `dinput.h:626`), and a runtime log confirms it: on 2026-12-20, in gamepad mode, the look hook logged `look hook: first mouse add: mouse (-2, 3), stick (0, 0), added (-2, 3)`, small per-frame values. In game, the camera turned with the mouse and did not jump
- Open: nothing

### Mouse axis getter

- Kind: signature
- Value: `0x00BE8170`, `LONG __thiscall OSInputGlobals::GetMouseAxis(UInt32 axis)` (name ours). `axis` 1 → `lX`, 2 → `lY`, 3 → `lZ` (wheel), otherwise 0
- Status: verified
- Found: 2026-12-20, objdump
- Evidence:
  ```
  be8170  mov    eax,DWORD PTR [esp+0x4]
  be8174  sub    eax,0x1
  be8177  je     0xbe819a
  be8179  sub    eax,0x1
  be817c  je     0xbe8191
  be817e  sub    eax,0x1
  be8181  je     0xbe8188
  be8183  xor    eax,eax
  be8185  ret    0x4
  be8188  mov    eax,DWORD PTR [ecx+0x1b2c]
  be818e  ret    0x4
  be8191  mov    eax,DWORD PTR [ecx+0x1b28]
  be8197  ret    0x4
  be819a  mov    eax,DWORD PTR [ecx+0x1b24]
  be81a0  ret    0x4
  ```
  13 callers (`call 0xbe8170`): `0x0061F9F2`, `0x0061FA01`, `0x0062773D`, `0x00627746`, `0x00627CC4`, `0x0065AF8D`, `0x0068AD49`, `0x0068AD5E`, `0x0076EF4C`, `0x0076EF59`, `0x0077C24D`, `0x0077C25C`, `0x0077C269`. Outside the poll and the constructor, no other code reads `+0x1B24` or `+0x1B28` directly.
  The camera look uses `0x0077C24D`/`0x0077C25C`/`0x0077C269` (see "Look input source switch"), only when `IsGamepadMode` is false. The cursor code uses `0x0061F9F2`/`0x0061FA01` (see "Cursor active byte"). The interface manager's update `0x006275F0` reads the wheel at `0x00627CC4` and keeps it in `+0x44` (`627cd1: fstp DWORD PTR [esi+0x44]`), but its reads of X and Y at `0x0062773D`/`0x00627746` are thrown away: `eax` is not read before `62775d: call 0x619620` or `627767: mov ecx,[esi+0x28]` overwrites it. `0x0076EF4C`/`0x0076EF59` (in `0x0076EF30`) add X and Y times `fMouseSensitivity` to `[this+0x718]`/`[this+0x71C]` with no gamepad check
- Open: which camera `0x0076EF30` moves (a free or debug camera?). `0x0065AF8D`, `0x0068AD49`, `0x0068AD5E` are not looked at

### Mouse button getter

- Kind: signature
- Value: `0x00BE81C0`, `int __thiscall OSInputGlobals::GetMouseButton(int button, int query)` (name ours). Button 0 left, 1 right; query 0 is down, 1 pressed this frame
- Status: verified
- Found: 2026-12-21, objdump
- Evidence: it swaps buttons 0 and 1 when `+0x1B4C` is set, then jumps by `query`. Query 1 is `0x00BE8214`: up in last frame's `rgbButtons` (`+0x1B44`) and down in the current ones (`+0x1B30`, see "OSInputGlobals mouse state"):
  ```
  be8214  test   BYTE PTR [edx+ecx*1+0x1b44],0x80
  be821c  jne    0xbe826e
  be821e  test   BYTE PTR [edx+ecx*1+0x1b30],0x80
  ```
  `be8257: ret 0x8`
- Open: nothing

### XInput pad state

- Kind: address
- Value: `0x011795A0` the current `XINPUT_STATE` of pad 0, `0x011795B0` last frame's copy, `0x011795C0` a byte set to 1 when `XInputGetState` succeeds and `OSInputGlobals+0x00` is 0
- Status: verified
- Found: 2026-12-20, objdump, `Xinput.h:194` (`XINPUT_GAMEPAD`: `wButtons`, `bLeftTrigger`, `bRightTrigger`, `sThumbLX`, ...)
- Evidence: "OSInputGlobals poll" fills all three. The readers of `0x011795C0` are "Stick getter", `0x00BE8C30`, `0x00BE92F0`, `0x00BE9392`, `0x00BE95E9`, `0x00BE97BA`, `0x00BE9851`.
  This byte is not what the look code checks. Gamepad mode is `IsGamepadMode` (`0x00477B00`), which reads `0x01075B28` and `0x01075CAC` (see "Gamepad mode"). It gates the stick getter, among others, and it reads 0 while the "360 Controller" option is off, because the option also sets `OSInputGlobals+0x00`
- Open: nothing

### Stick getter

- Kind: signature
- Value: `0x00BE7EE0`, `int __thiscall OSInputGlobals::GetStickAxis(int pad, int axis)` (name ours). Axes 7 to 10 are `sThumbLX`, `sThumbLY`, `sThumbRX` and `sThumbRY` of XInput pad 0, whatever `pad` is, or 0 while `0x011795C0` is 0 (see "XInput pad state"). Axes 1 to 6 are fields of a DirectInput joystick, picked by `pad`. Any other axis gives 0
- Status: verified
- Found: 2026-12-20, objdump, `pefile` (jump table), `Xinput.h:194-209`
- Evidence:
  ```
  be7ee0  mov    eax,DWORD PTR [esp+0x4]    ; pad
  be7ee4  lea    eax,[eax+eax*4]
  be7ee7  shl    eax,0x5
  be7eea  lea    ecx,[eax+ecx*1+0x34]       ; joystick state: this + 0x34 + pad * 0xA0
  be7eee  mov    eax,DWORD PTR [esp+0x8]    ; axis
  be7ef2  add    eax,0xffffffff
  be7ef5  cmp    eax,0x9
  be7ef8  ja     0xbe7f70                   ; return 0
  be7efa  jmp    DWORD PTR [eax*4+0xbe7f78]
  ...
  be7f24  cmp    BYTE PTR ds:0x11795c0,0x0  ; axis 7
  be7f2b  je     0xbe7f70
  be7f2d  movsx  eax,WORD PTR ds:0x11795a8  ; XINPUT_STATE + 8 = sThumbLX
  be7f34  ret    0x8
  ```
  Axes 8, 9 and 10 make the same check and read the next three words: `be7f40: movsx eax,WORD PTR ds:0x11795aa`, `be7f53: movsx eax,WORD PTR ds:0x11795ac`, `be7f66: movsx eax,WORD PTR ds:0x11795ae`. The jump table at `0x00BE7F78` is `be7f01 be7f06 be7f0c be7f12 be7f18 be7f1e be7f24 be7f37 be7f4a be7f5d`
- Open: nothing the plugin needs

## Gamepad mode

Method for this section: the linear `objdump` of `.text`, grepped for the
addresses. Setting names read with `pefile` from the `Setting` objects
(vtable, value at `+0x4`, name at `+0x8`, as in "Controls settings next to
g_OSInputGlobals").

### IsGamepadMode

- Kind: signature
- Value: `0x00477B00`, `bool __cdecl IsGamepadMode()` (name ours). Returns 1 when the pad-connected byte `0x01075B28` is non-zero and the controller-off byte `0x01075CAC` is zero, else 0. No arguments
- Status: verified
- Found: 2026-12-20, objdump
- Evidence:
  ```
  477b00  cmp    BYTE PTR ds:0x1075b28,0x0
  477b07  je     0x477b18
  477b09  cmp    BYTE PTR ds:0x1075cac,0x0
  477b10  jne    0x477b18
  477b12  mov    eax,0x1
  477b17  ret
  477b18  xor    eax,eax
  477b1a  ret
  ```
  48 call sites (`grep -c 'call   0x477b00'`), among them the look code (see "Look input source switch") and the menu mode-change notifier `0x00621760` (`621852: call 0x477b00`, result passed to each menu's vtable `+0x44`)
- Open: most of the 48 callers are not looked at. Patching this function would switch every one of them, menus included, to keyboard/mouse, so a fix belongs at the look call site instead

### Pad connected byte

- Kind: address
- Value: `0x01075B28`, a byte: 1 when `XInputGetState(0, ...)` returned `ERROR_SUCCESS` on the interface manager's last poll. Not the same byte as `0x011795C0` in "XInput pad state"
- Status: verified
- Found: 2026-12-20, objdump
- Evidence: the only two writes, both straight from an `XInputGetState` result:
  ```
  627673  push   0x0                        ; dwUserIndex = 0
  627691  call   0x7f3746                   ; XInputGetState
  627696  test   eax,eax
  627698  sete   al
  6276a2  mov    ds:0x1075b28,al
  ...
  629b2b  push   ebx                        ; ebx = 0, dwUserIndex
  629b2c  call   0x7f3746                   ; XInputGetState
  629b31  test   eax,eax
  629b33  sete   cl
  629b36  mov    BYTE PTR ds:0x1075b28,cl
  ```
  `0x006275F0`, the interface manager's update (see "Interface manager"), holds `0x00627691`. It keeps the previous value in `0x01075CE0`. When it changes it shows a message with the value of `sLostController` (`0x00F64EA8`, "The Xbox 360 Controller has been disconnected. Click OK to use the Keyboard/Mouse, ...") if the pad was connected before, else `sControllerOption` (`0x00F64EB4`, "Turn off 360 Controller in the Controls section of the Settings menu to switch back to Keyboard/Mouse."), then calls `0x00621760` with the new value:
  ```
  6276b6  mov    cl,BYTE PTR ds:0x1075ce0
  6276bc  cmp    cl,al
  6276be  je     0x627719
  6276c0  cmp    cl,0x1
  6276c5  jne    0x6276e1
  6276cd  mov    edx,DWORD PTR ds:0xf64ea8   ; sLostController
  ...
  6276e6  mov    ecx,DWORD PTR ds:0xf64eb4   ; sControllerOption
  6276f8  call   0x619700                   ; message box
  6276fd  movzx  edx,BYTE PTR ds:0x1075b28
  62770a  call   0x621760                   ; notify menus
  ```
- Open: nothing

### 360 Controller option

- Kind: address
- Value: `0x01075CAC`, a byte: 1 when the player has set Settings → Controls → "360 Controller" to off. Written only by `0x00621870`, `void __thiscall SetControllerOff(bool off)` (name ours, `this` is the interface manager), whose only caller is the option's callback `0x0067A4C0`
- Status: verified
- Found: 2026-12-20, objdump, `pefile`
- Evidence: the setter also passes `!off` to the menu notifier and stores `off` in `OSInputGlobals+0x00`, the byte that makes the poll clear `0x011795C0` (see "OSInputGlobals poll"):
  ```
  621870  mov    ecx,DWORD PTR ds:0x1075b24
  621877  mov    bl,BYTE PTR [esp+0x8]      ; off
  62187b  test   bl,bl
  62187d  sete   al
  621880  mov    BYTE PTR ds:0x1075cac,bl
  621886  push   eax
  621887  call   0x621760                   ; notify menus
  62188c  mov    ecx,DWORD PTR ds:0x107a0d4
  621892  call   0x6e4eb0                   ; returns g_OSInputGlobals
  621897  mov    BYTE PTR [eax],bl          ; OSInputGlobals+0x00 = off
  62189a  ret    0x4
  ```
  The callback:
  ```
  67a4dc  cmp    DWORD PTR [ecx+0x14],0x1   ; option value
  67a4e0  mov    ecx,DWORD PTR ds:0x1075b24
  67a4e6  sete   bl
  67a4e9  test   bl,bl
  67a4eb  sete   dl
  67a4ee  push   edx                        ; off = (value != 1)
  67a4ef  call   0x621870
  ```
  It is registered with the label at `0x00F64EC0`, the value of the game setting `sDisableXBoxController` (`0x00F64EBC`, default "360 Controller"), and the values `sOn`/`sOff`:
  ```
  682f01  mov    edx,DWORD PTR ds:0xf62d60   ; sOn
  682f07  mov    ecx,DWORD PTR ds:0xf62d6c   ; sOff
  682f0e  mov    edx,DWORD PTR ds:0xf64ec0   ; sDisableXBoxController
  682f1d  push   0x67a4c0                   ; callback
  682f24  call   0x67a6c0                   ; add option
  ```
  `0x006E4EB0` is a getter: `6e4eb0: mov eax,ds:0x11795c4`, `6e4eb5: ret`
- Open: that option value 1 means "on" is read from the code, not seen in the menu. Whether the option is saved to the INI and under what name is unknown

## Camera look

Method for this section: the linear `objdump` of `.text`. Setting names from the
static initialisers that construct each `Setting` (`push <name>; mov ecx,<setting>; call <ctor>`), strings read with `pefile`.

### Look input source switch

- Kind: address
- Value: `0x0077BFE8`, in the function at `0x0077B3A0` (name ours: the player look handler; `__thiscall`, `ret 0x10`, `this` kept in `ebp`; callers `0x00695B88`, `0x007868B3`, `0x007889D3`). The function switches on the dword `0x0108D0A0`, the VATS mode (see "VATS mode"); case 0 (`0x0077BFB8`), no VATS, is the look code for first and third person alike. There it calls `IsGamepadMode` and takes either the right stick or the mouse, never both:
  - gamepad mode: right stick, axes 9 and 10 of "Stick getter", scaled by `iXenonHorizLookAccel`, `iXenonVertLookAccel`, `fXenonHorizLookSpeed`, `fXenonVertLookSpeed`, `fXenonMinLookSpeed`
  - otherwise: `GetMouseAxis` 1, 2, 3 at `0x0077C24D`, `0x0077C25C`, `0x0077C269`, raw counts
- Status: verified
- Found: 2026-12-20, objdump, `pefile`
- Evidence:
  ```
  77bfc5  mov    ecx,DWORD PTR ds:0x107a0d4
  77bfcb  call   0x6e4eb0                   ; g_OSInputGlobals
  77bfd8  mov    esi,eax
  77bfe0  mov    DWORD PTR [esp+0x14],ebx   ; Y = 0
  77bfe4  mov    DWORD PTR [esp+0x1c],ebx   ; wheel = 0
  77bfe8  call   0x477b00                   ; IsGamepadMode
  77bfed  test   al,al
  77bfef  mov    ecx,esi
  77bff1  je     0x77c24b                   ; not gamepad: mouse
  77bff7  cmp    BYTE PTR ds:0x107ba67,bl
  77bffd  je     0x77c09c
  ...
  77c09c  push   0x9
  77c09e  push   ebx                        ; pad 0
  77c09f  call   0xbe7ee0                   ; right stick X
  77c0a4  push   0xa
  77c0a6  push   ebx
  77c0af  call   0xbe7ee0                   ; right stick Y
  77c0bd  cmp    eax,0x21f1                 ; dead zone 8689
  ...                                       ; float scaling, ftol at 0xc00690
  77c21d  mov    DWORD PTR [esp+0x18],eax   ; X
  77c233  mov    DWORD PTR [esp+0x14],esi   ; Y
  77c249  jmp    0x77c276
  77c24b  push   0x1
  77c24d  call   0xbe8170                   ; GetMouseAxis(1)
  77c252  mov    edi,eax
  77c254  push   0x2
  77c256  mov    ecx,esi
  77c258  mov    DWORD PTR [esp+0x1c],edi   ; X
  77c25c  call   0xbe8170                   ; GetMouseAxis(2)
  77c261  push   0x3
  77c263  mov    ecx,esi
  77c265  mov    DWORD PTR [esp+0x18],eax   ; Y
  77c269  call   0xbe8170                   ; GetMouseAxis(3)
  77c26e  mov    DWORD PTR [esp+0x1c],eax   ; wheel
  77c272  mov    esi,DWORD PTR [esp+0x14]
  77c276  cmp    BYTE PTR ds:0x107bcd0,0x0  ; both paths meet: bInvertYValues
  77c27d  je     0x77c285
  77c27f  neg    esi
  77c285  test   BYTE PTR [ebp+0x5dc],0x2
  77c28c  je     0x77c29e
  77c28e  xor    esi,esi                    ; look disabled: zero all
  ```
  Look-switch table at `0x0077C670`: `['0x77bfb8', '0x77b55e', '0x77b55e', '0x77b55e', '0x77b3c8']`.
  Settings (initialiser: name string, `Setting` object): `cf8fa2 push 0xe18d00 "bInvertYValues:Controls"`, `mov ecx,0x107bccc`; `cf8e5a push 0xe18c20 "fMouseSensitivity:Controls"`, `mov ecx,0x107bcdc`; `cf92d2 push 0xe18f24 "iXenonHorizLookAccel:Controls"`, `mov ecx,0x107bd00`; `cf92f2 push 0xe18f44 "iXenonVertLookAccel:Controls"`, `mov ecx,0x107bb24`; `cf924a push 0xe18ec8 "fXenonMinLookSpeed:Controls"`, `mov ecx,0x107bab8`; `cf927a push 0xe18ee4 "fXenonHorizLookSpeed:Controls"`, `mov ecx,0x107bbac`; `cf92aa push 0xe18f04 "fXenonVertLookSpeed:Controls"`, `mov ecx,0x107bb3c`. The look code reads each value at object `+0x4`
- Open: nothing. The stick's scaling is in "Stick scaling"

### Stick scaling

- Kind: address
- Value: `0x0077C09C`-`0x0077C249`, in the look handler's gamepad path (see "Look input source switch"). It turns the right stick into X and Y, the whole numbers the hook adds the mouse to. With x and y the raw axes, dt the frame time in seconds (see "Look frame time"):
  1. An axis with |value| below 8689 is set to 0. Each axis has its own dead zone, and what is left is not rescaled: just outside it the axis starts at 8689, not at 0.
  2. a = |x| / 32767, b = |y| / 32767, L = min(1, √(a² + b²)).
  3. X = trunc(a / L × max(`fXenonMinLookSpeed`, L^`iXenonHorizLookAccel`) × `fXenonHorizLookSpeed` × dt)
  4. Y = trunc(b / L × max(`fXenonMinLookSpeed`, L^`iXenonVertLookAccel`) × `fXenonVertLookSpeed` × dt)
  5. X gets the sign of x, Y the opposite sign of y (stick up is a negative Y, as with the mouse).

  Afterwards X and Y get the same treatment as the mouse's: invert-Y, `fMouseSensitivity` and the zoom factor (see "Look rotation apply", "Look turn scale"). So `fMouseSensitivity` changes the stick's speed too
- Settings, value address and default: `fXenonMinLookSpeed` `0x0107BABC` 0.05, `fXenonHorizLookSpeed` `0x0107BBB0` 1500, `fXenonVertLookSpeed` `0x0107BB40` 1200, `iXenonHorizLookAccel` `0x0107BD04` 2, `iXenonVertLookAccel` `0x0107BB28` 2
- What follows from the formula:
  - The "Accel" settings are the exponent of the response curve, not an acceleration over time. Nothing is remembered between frames.
  - The curve uses the length L of both axes together, so pushing diagonally does not slow either axis. L stops at 1 but a and b are not reduced, so a stick that reports both axes full turns both at full speed.
  - With the defaults the minimum speed never applies in normal look: L is at least 8689 / 32767 = 0.265 outside the dead zone, and 0.265² = 0.070 is above 0.05. It applies while Toggle POV is held, where X is divided by 5 first (see "Hold-to-orbit look flags").
  - The fraction cut off by trunc is lost, not carried over. So the stick turns a little slower than its settings say, most of all just outside the dead zone, and by an amount that depends on the frame time. Computed with the defaults and `fMouseSensitivity` 0.002, no zoom, in degrees per second:

    | Stick X | without the cut | 10 ms frames | 16 ms | 17 ms | 33 ms |
    | --- | --- | --- | --- | --- | --- |
    | 8689 | 12.1 | 11.5 | 7.2 | 6.7 | 10.4 |
    | 16384 | 43.0 | 34.4 | 43.0 | 40.4 | 41.7 |
    | 32767 | 171.9 | 160.4 | 171.9 | 168.5 | 170.2 |
- Status: verified (the code, and the formula against it in an emulator); not measured in game
- Found: 2026-12-20, objdump (raw bytes checked for `fdiv`/`fidivr`, whose operand order disassemblers can swap), Unicorn
- Evidence: the dead zone is quoted in "Look input source switch". Then:
  ```
  77c112  fild   DWORD PTR [esp+0x18]       ; |x|
  77c11a  fld    QWORD PTR ds:0xdc8dc8      ; 32767.0
  77c120  fdiv   st(1),st                   ; dc f9
  77c124  fstp   DWORD PTR [esp+0x54]       ; a
  77c128  fidivr DWORD PTR [esp+0x14]       ; da 7c 24 14
  77c12c  fstp   DWORD PTR [esp+0x58]       ; b
  77c132  fstp   DWORD PTR [esp+0x5c]       ; 0
  77c136  call   0x432bd0                   ; length of the vector at ecx = esp+0x54
  77c13f  fld1
  77c145  fcom   st(1)                      ; L above 1: L = 1
  ...
  77c162  fdiv   st,st(1)
  77c166  fstp   DWORD PTR [esp+0x28]       ; a / L
  77c16e  fdiv   st,st(1)
  77c170  fstp   DWORD PTR [esp+0x20]       ; b / L
  77c17e  cmp    eax,ecx                    ; loop iXenonHorizLookAccel times
  77c180  jge    0x77c191
  77c182  fld    DWORD PTR [esp+0x18]       ; starts at 1
  77c189  fmul   st,st(1)                   ; times L
  ...                                       ; the same for Y in [esp+0x14]
  77c1d4  fcom   st(1)                      ; the larger of that and fXenonMinLookSpeed
  ...
  77c1f8  fld    DWORD PTR [esp+0x18]
  77c1fc  fmul   DWORD PTR [esp+0x28]       ; a / L
  77c200  fmul   DWORD PTR [esp+0x24]       ; fXenonHorizLookSpeed
  77c204  fld    DWORD PTR [esp+0x7c]       ; dt
  77c20a  fmulp  st(2),st
  77c20e  call   0xc00690                   ; ftol: whole number, toward 0
  ```
  Defaults: `cf9240 fld ds:0xdb91dc` = 0.05, `cf9270 fld ds:0xdc22f0` = 1500, `cf92a0 fld ds:0xdc2190` = 1200, `cf92d0 push 0x2`, `cf92f0 push 0x2`; each initialiser then names its setting as listed in "Look input source switch".
  Emulator: `0x0077C09C`-`0x0077C276` run on the exe's own bytes, with x and y written to `0x011795AC`/`0x011795AE`, against the formula, for 20,000 random sticks and frame times of 10 to 166 ms, half of them with random settings. 19,988 gave the same X and Y. The other 12 differ by 1 where the untruncated value is within 0.001 of a whole number, which is float rounding
- Open: nothing the plugin needs

### Look frame time

- Kind: address
- Value: the look handler's first stack argument (`[esp+0x7c]` in the look code), in seconds. Outside VATS it is the time since the last frame in whole milliseconds from `GetTickCount`, held between 10 and 166, × 0.001, × the game's time multiplier `0x00F75450` (1 at normal speed). So the stick turns less per frame in slow motion, and a frame longer than 166 ms counts as 166. A frame shorter than 10 ms is padded with `Sleep` and counts as 10
- The timer (name ours) is the static object at `0x01090BA0`: `+0x04` a fixed frame time in milliseconds that replaces the measured one when it is not 0, `+0x0C` (`0x01090BAC`) the result, `+0x10` the last tick count. Its update is `0x0086C280` (`__thiscall`, the tick count as its one argument)
- Status: verified (the code); not measured in game
- Found: 2026-12-20, objdump, `pefile` (imports, constants)
- Evidence: the update:
  ```
  6e43bb  call   DWORD PTR ds:0xd9b090      ; GetTickCount
  6e43c1  push   eax
  6e43c2  mov    ecx,0x1090ba0
  6e43c7  call   0x86c280
  ...
  86c299  fcomp  DWORD PTR [esi+0x4]        ; fixed frame time, 0 = none
  86c2a1  jnp    0x86c2f8
  ...
  86c2fa  sub    eax,DWORD PTR [esi+0x10]   ; ms since the last frame
  86c309  cmp    eax,0xa6
  86c312  jbe    0x86c31b
  86c314  mov    eax,0xa6                   ; at most 166
  86c31b  cmp    eax,0xa
  86c31e  jae    0x86c333
  86c328  call   DWORD PTR ds:0xd9b074      ; Sleep(10 - ms)
  86c32e  mov    eax,0xa                    ; at least 10
  86c345  fmul   QWORD PTR ds:0xdbbcb0      ; 0.001
  86c34e  fstp   DWORD PTR [esi+0xc]
  86c354  fmul   DWORD PTR ds:0xf7544c      ; current time multiplier
  86c35b  fstp   DWORD PTR [esi+0xc]
  ```
  On the way to the player's per-frame update, which hands its argument on to the look handler:
  ```
  6e476a  fld    DWORD PTR ds:0x1090bac
  6e477d  mov    ecx,0x108d098              ; VATS object
  6e4782  call   0x7cf0c0
  6e4787  fmul   DWORD PTR [esp+0x4]
  6e478b  mov    edx,DWORD PTR [esi+0x2f8]
  6e47a3  call   edx                        ; 0x00788350
  ...
  7889c1  fld    DWORD PTR [ebp+0x8]
  7889d0  fstp   DWORD PTR [esp]
  7889d3  call   0x77b3a0                   ; look handler
  ```
  `0x007CF0C0` returns `[0x00F75450]` / `[0x00F7544C]` unless the VATS mode is 4 (`7cf0ca: cmp DWORD PTR [esi+0x8],0x4`, `7cf106: fld ds:0xf75450`, `7cf10d: fdiv ds:0xf7544c`), so the second multiplier cancels the first. Both are 1.0 in the exe
- Open: nothing the plugin needs. The fixed frame time is set from `iFPSClamp:General` (value `0x0107A4D8`; `cf4862: push 0xe118d8`, `cf4867: mov ecx,0x107a4d4`) as 1000 / value when that is 1 to 199: `6eb58a: mov eax,ds:0x107a4d8`, `6eb5b0: fdivr QWORD PTR ds:0xdb8c48` (1000.0), `6eb5ba: fstp DWORD PTR ds:0x1090ba4`. It is 0, the default, in this install's INI. `0x006ED97E` does the same from `iFPS:CameraPath` (value `0x0107A478`; `cf4960: push 0x3c`, `cf4962: push 0xe119d8`, `cf4967: mov ecx,0x107a474`), but only when control 30 (`6ed8d6: push 0x1e`) switches on a mode that makes a numbered folder or file name (`"%s%03d"`, `0x006ED92F`), by its setting a camera path recording; switching it off sets 0 again (`0x006ED992`)

### VATS mode

- Kind: address
- Value: `0x0108D0A0`, a dword: field `+0x8` of the static object at `0x0108D098` (the VATS object, name ours). Set by `0x007CFB90` (`__thiscall`, the new mode as its one stack argument). 0 is no VATS, the only mode in which the look handler reads the stick or the mouse, so the look hook does not run in VATS. 1 to 3 share one case, which works on the target in `0x0108D014`; 4 works on the first entry of the object's list
- Status: verified (the field, its setter, the case table, and that the Vats control sets modes 1 and 2)
- Found: 2026-12-20, objdump, `pefile` (tables, vtables by RTTI name)
- Evidence: the look handler and its table at `0x0077C670`:
  ```
  77b3a3  mov    eax,ds:0x108d0a0
  77b3ac  cmp    eax,0x4
  77b3bb  ja     0x77c660                   ; return
  77b3c1  jmp    DWORD PTR [eax*4+0x77c670] ; 77bfb8 77b55e 77b55e 77b55e 77b3c8
  ```
  The object is constructed at `cfc710: mov ecx,0x108d098`, `cfc715: call 0x7cf2a0`, with mode 0 (`7cf2da: mov DWORD PTR [esi+0x8],edi`, `edi` = 0). The setter:
  ```
  7cfbb6  mov    esi,ecx
  7cfbb8  mov    edi,DWORD PTR [esp+0x28]   ; new mode
  7cfbbe  cmp    edi,DWORD PTR [esi+0x8]
  7cfbc1  je     0x7cfeae                   ; no change
  ...
  7cfe20  mov    DWORD PTR [esi+0x8],edi
  ```
  `VATSMenu`'s vtable is `0x00E048D4`; its slot `+0x2C` is `0x006954A0`, which holds this code. Control 16 (`0x10`) is "Vats" (see "Control names"):
  ```
  695b02  push   0x1
  695b04  push   0x10
  695b08  call   0xbe97a0                   ; control 16
  ...
  695b32  push   0x1                        ; mode 1
  695b34  mov    ecx,0x108d098
  695b39  call   0x7cfb90
  ...                                       ; control 16 up, mode was 1:
  695b5f  push   0x2                        ; mode 2
  695b66  call   0x7cfb90
  ```
  Case 1-3: `77b568: mov esi,DWORD PTR ds:0x108d014`. Case 4: `77b3c8: mov ecx,0x108d098`, `77b3cd: call 0x7cf350` (returns the first list entry). Mode 4 is set at `0x0068DDFC`
- Open: what modes 1 to 4 each stand for. Not needed by the plugin

### Look code skip flags

- Kind: struct offset
- Value: `+0x6E4` to `+0x6E7` of the player, 4 bytes. When any is set, case 0 returns before it reads the stick or the mouse
- Status: verified (the check); unverified (what each flag stands for)
- Found: 2026-12-20, objdump
- Evidence:
  ```
  77bfb8  call   0x76b7c0
  77bfbd  test   al,al
  77bfbf  jne    0x77c660                   ; return
  ...
  76b7c0  cmp    BYTE PTR [ecx+0x6e5],0x0
  76b7c7  jne    0x76b7e7
  76b7c9  cmp    BYTE PTR [ecx+0x6e4],0x0
  76b7d0  jne    0x76b7e7
  76b7d2  cmp    BYTE PTR [ecx+0x6e6],0x0
  76b7d9  jne    0x76b7e7
  76b7db  cmp    BYTE PTR [ecx+0x6e7],0x0
  76b7e2  jne    0x76b7e7
  76b7e4  xor    eax,eax
  76b7e6  ret
  76b7e7  mov    eax,0x1
  ```
- Open: what sets them. Not needed by the plugin: the mouse is blocked exactly when the stick is

### Look rotation apply

- Kind: address
- Value: after the switch, X (`[esp+0x18]`) and Y (`[esp+0x14]`) are multiplied by `fMouseSensitivity` (`0x0107BCE0`) and passed to `0x00765400` (X) and `0x007654D0` (Y) on `this`. The second branch is the orbit camera (see "Hold-to-orbit look flags"): with `0x0107BA5B` or `0x0107BA67` set, and the player's fade state 0 (see "Actor fade state"), they are added to the orbit angles `0x0107BDC0` (X) and `0x0107BDB8` (Y) instead, and the player does not turn. X is multiplied by `fVanityModeXMult` (30), Y by `fVanityModeYMult` (10), and both by the frame time and π/180; `fMouseSensitivity` is not used. There the gamepad check is repeated: in gamepad mode Y is dropped
- What the two calls do: `0x00765400` adds its argument to the heading, `0x007654D0` adds its argument to the pitch, in radians (see "Actor pitch and heading")
- When the heading turns: only if the player's sit state (vtable `+0x214`) is 0. In state 4, seated, X × `fMouseSensitivity` goes to the seated heading instead, without the zoom factor f (see "Seated heading"). In any other state X does nothing. Nor does it while `[this+0xFC]` is not 0 (`77c508`), the process's vtable `+0x3E0` returns 10 (`77c517`), or a skip flag is set (`77c527`, see "Look code skip flags"). Y has none of these conditions
- Status: verified
- Found: 2026-12-20, objdump
- Evidence:
  ```
  77c43b  cmp    BYTE PTR ds:0x107ba5b,0x0
  77c442  jne    0x77c44d
  77c444  cmp    BYTE PTR ds:0x107ba67,0x0
  77c44b  je     0x77c4bb
  77c458  call   eax                        ; [ebp+0x60] vtable +0x608
  77c45a  test   eax,eax
  77c45c  jne    0x77c4bb
  77c45e  cmp    BYTE PTR ds:0x1075b28,al   ; pad connected
  77c464  fild   DWORD PTR [esp+0x18]       ; X
  77c468  fld    QWORD PTR ds:0xdc2df0      ; pi/180
  77c470  fld    DWORD PTR ds:0xf5e9d4      ; fVanityModeXMult
  77c478  fld    DWORD PTR [esp+0x7c]       ; frame time
  77c480  fld    DWORD PTR ds:0x107bdc0
  77c48a  fstp   DWORD PTR ds:0x107bdc0
  77c490  je     0x77c49e
  77c492  cmp    BYTE PTR ds:0x1075cac,al   ; 360 Controller off
  77c498  je     0x77c649                   ; gamepad mode: skip Y
  77c49e  fimul  DWORD PTR [esp+0x14]       ; Y
  77c4a2  fmul   DWORD PTR ds:0xf5e9e0      ; fVanityModeYMult
  77c4b0  fstp   DWORD PTR ds:0x107bdb8
  ...
  77c4ce  fild   DWORD PTR [esp+0x18]       ; X
  77c4db  fmul   DWORD PTR ds:0x107bce0     ; fMouseSensitivity
  77c617  call   0x765400
  77c620  fild   DWORD PTR [esp+0x14]       ; Y
  77c627  fmul   DWORD PTR ds:0x107bce0     ; fMouseSensitivity
  77c642  call   0x7654d0
  ```
  `0x007654D0` adds its argument to `[this+0x20]` and calls `0x00765440`: `7654d0: fld DWORD PTR [ecx+0x20]`, `7654d4: fadd DWORD PTR [esp+0x8]`, `7654e3: call 0x765440`. `0x00765400` gets a value from `this` vtable `+0x2BC`, adds its argument, and passes it to vtable `+0x2C4`
- Open: nothing the plugin needs. What `[this+0xFC]` is was not looked into

### Look hook site

- Kind: address
- Value: `0x0077C276`, the first instruction all paths of the look switch share: `cmp BYTE PTR ds:0x107bcd0,0x0` (7 bytes `80 3D D0 BC 07 01 00`, the `bInvertYValues` value), followed by `je 0x77c285` at `0x0077C27D`. Here X is in both `edi` and `[esp+0x18]`, and Y is in both `esi` and `[esp+0x14]`, on every path. Later code uses both copies: the registers to decide whether to turn, and the stack slots for the amount, so a hook that changes X or Y must write both
- Status: verified
- Found: 2026-12-20, objdump (raw bytes with `--start-address=0x77c26e`; jump targets grepped across all of `.text`)
- Evidence: the bytes:
  ```
  77c272:	8b 74 24 14          	mov    esi,DWORD PTR [esp+0x14]
  77c276:	80 3d d0 bc 07 01 00 	cmp    BYTE PTR ds:0x107bcd0,0x0
  77c27d:	74 06                	je     0x77c285
  77c27f:	f7 de                	neg    esi
  77c281:	89 74 24 14          	mov    DWORD PTR [esp+0x14],esi
  ```
  Jumps that reach it, from all of `.text` (`grep -E '(j[a-z]+|call) +0x77c27[6-9a-c]$'`): `77c0ea: je 0x77c276`, `77c241: je 0x77c276`, `77c249: jmp 0x77c276`, plus the fall-through from the mouse path at `0x0077C272` and `77c08d: jmp 0x77c272`. Nothing references `0x77c277`–`0x77c27c`, so overwriting the 7 bytes with a 5-byte `jmp` and 2 `nop`s breaks no jump.
  X and Y in registers and stack agree on each path:
  - stick, both axes: `77c09c`–`77c0ab` sets `edi` and `[esp+0x20]` after two pushes (= `[esp+0x18]`); `77c0c8 xor edi,edi` / `77c0ca mov [esp+0x18],edi`; `77c0e2 mov esi,[esp+0x14]` before `77c0ea`; `77c21b mov edi,eax` / `77c21d mov [esp+0x18],eax`; `77c231 mov esi,eax` / `77c233 mov [esp+0x14],esi`; the negations at `77c239`/`77c23b` and `77c243`/`77c245` write both
  - stick, `0x0107BA67` set: `77c05f`–`77c066` sets `edi` and `[esp+0x18]`, or `77c087`/`77c089` zeroes both; `[esp+0x14]` is still 0 from `77bfe0`, and `77c272` loads it into `esi`
  - mouse: `77c252 mov edi,eax` / `77c258 mov [esp+0x1c],edi` after one push (= `[esp+0x18]`); `77c272 mov esi,[esp+0x14]`
  Uses after the site: `77c4bb: test edi,edi`, `77c4ce: fild [esp+0x18]`, `77c61c: test esi,esi`, `77c620: fild [esp+0x14]`, `77c64d: test edi,edi`, `77c651: test esi,esi`.
  In the `0x0107BA67` branch the right stick's Y goes to `[esp+0x1c]` (`77c03d: mov [esp+0x24],eax` after two pushes), the slot the mouse path fills with the wheel, and `esi` stays 0, so a hook here adds mouse X and Y in that branch too. `0x0107BA67` means the view button is held (see "Hold-to-orbit look flags").
  Confirmed in game on 2026-12-20: the plugin log has `look hook: installed at 0x0077C276, stub at 0x79AA1F70` (so the 7 bytes matched before patching) and `look hook: first mouse add: mouse (-2, 3), stick (0, 0), added (-2, 3)`. In game, mouse and stick together turn the camera in first person, menus work, and invert-Y flips both
- Open: nothing

### Look hook floating-point state

- Kind: address
- Value: at `0x0077C276` (see "Look hook site") the look code has no floating-point value of its own in a register, so the hook does not save the x87 or SSE registers. The x87 stack holds nothing the look code pushed, on any path, and the look handler (`0x0077B3A0`-`0x0077C66F`) contains no MMX or SSE instruction
- Status: verified (that the look code keeps nothing there); unverified (that no caller up the stack relies on an SSE register: this rests on the usual x86 calling convention, in which a called function may overwrite all of them)
- Found: 2026-12-20, objdump
- Evidence: SSE: `grep -cE 'xmm|mm[0-7]'` over the disassembly from `0x0077B3A0` up to the jump table at `0x0077C670` gives 0.
  x87: each path from the start of case 0 pops all it pushes. Common start: `77bfd0 fldz`, `77bfd2 fstp ds:0x107ba0c`. Then:
  - mouse (`0x0077C24B`-`0x0077C272`): no x87 instruction
  - stick, both axes 0 (`77c0ea je 0x77c276`): none on the way
  - stick, `0x0107BA67` set: one value, taken by `ftol`:
    ```
    77c024  fild   DWORD PTR [esp+0x20]
    77c028  fmul   QWORD PTR ds:0xdc0ac8
    77c02e  fmul   DWORD PTR [esp+0x7c]
    77c032  call   0xc00690                   ; ftol, pops it
    ```
  - stick, scaled (`0x0077C112`-`0x0077C249`): the last values left are taken by two `ftol` calls:
    ```
    77c1ac  fstp   st(0)                      ; empty
    77c1cc  fld    DWORD PTR [esp+0x18]
    77c1d0  fld    DWORD PTR [esp+0x2c]
    77c1d8  fstp   st(1)                      ; 1 left
    77c1e3  fld    DWORD PTR [esp+0x14]
    77c1e7  fcomp  st(1)
    77c1f0  fstp   DWORD PTR [esp+0x14]       ; or 77c1f6 fstp st(0): empty
    77c1f8  fld    DWORD PTR [esp+0x18]
    77c204  fld    DWORD PTR [esp+0x7c]
    77c208  fld    st(0)
    77c20a  fmulp  st(2),st
    77c20c  fxch   st(1)                      ; 2 left
    77c20e  call   0xc00690                   ; X, 1 left
    77c213  fld    DWORD PTR [esp+0x14]
    77c225  fmulp  st(1),st                   ; 1 left
    77c227  call   0xc00690                   ; Y, empty
    ```
  `0x00C00690` pops its operand and returns an integer in `eax`:
  ```
  c006a2  fstp   QWORD PTR [esp]
  c006a5  cvttsd2si eax,QWORD PTR [esp]
  c006aa  leave
  c006ab  ret
  ```
  After the site the first x87 instruction loads its own value: `77c29e: fild DWORD PTR [esp+0x1c]`.
- Open: nothing the plugin needs. A value a caller left on the x87 stack would survive the hook anyway, because compiled C++ pops what it pushes

### Hold-to-orbit look flags

- Kind: address
- Value: the game's "vanity mode" (the name in its settings): the camera circles the player, who does not turn. Three bytes:
  - `0x0107BA5B`: the orbit camera is on, for either reason below
  - `0x0107BA67`: control 13, "Toggle POV", is held (see "Control names")
  - `0x0107BA64`: the orbit camera started by itself (see "Auto vanity mode")

  Pressing Toggle POV switches to third person and turns the orbit camera on at once. Letting go turns it off. If that was before `fVanityModeDelay` (`0x00F5E970`, 0.25 s) it was a tap, and the view switches. While the button is held in gamepad mode, the look code uses one stick axis at a time. Y goes to the wheel slot `[esp+0x1c]`, which changes the camera distance `0x0107BDBC`, and it wins whenever it is outside the dead zone: it is compared with X / 5, which is at most 6553, below the dead zone of 8689. X / 5 is left to turn the orbit camera, but at full stick that is `fXenonMinLookSpeed` × `fXenonHorizLookSpeed` × frame time = 0.05 × 1500 × frame time, cut to a whole number: 0 above 75 frames per second, 1 at 60, which turns the camera 0.5 degrees per frame. The hook adds the mouse after that step, so the mouse is not affected. That leaves no stick input for up and down, and the orbit code drops Y in gamepad mode (see "Look rotation apply"), the plugin's mouse Y included. So with the plugin the mouse turns the orbit camera sideways only
- Status: verified (the writes, the settings, the control, and where stick and mouse go; in game, that the mouse turns the orbit camera sideways only and the stick's Y changes the distance); unverified (that the view is third person during the hold: `+0x5AA`, which `0x00775430(0)` sets to 1, is a sibling of `+0x5A8`, FOSE's `bThirdPerson`)
- Found: 2026-12-20, objdump, `pefile` (setting names)
- Evidence: in `0x00788350`, the player's per-frame update (slot `+0x2F8` of `PlayerCharacter`'s vtable `0x00E18114`; it calls the look handler at `0x007889D3`, before this code):
  ```
  78a453  push   0x1
  78a455  push   0xd
  78a459  call   0xbe97a0                   ; control 13 state
  ...
  78a474  test   BYTE PTR [ebx+0x5dc],0x10  ; view switch disabled (FOSE: kControlFlag_POVSwitch)
  ...
  78a49a  cmp    BYTE PTR ds:0x107ba5b,al
  78a4a5  mov    BYTE PTR ds:0x107ba67,0x1
  78a4ac  jne    0x78a4f7                   ; orbit already on
  78a4ba  push   0x0
  78a4be  call   0x775430                   ; view: third person
  78a4cd  mov    BYTE PTR ds:0x107ba64,0x0
  78a4d4  mov    BYTE PTR ds:0x107ba5b,0x1
  78a4f7  fld    DWORD PTR ds:0x107ba70     ; held time
  78a4fd  fadd   DWORD PTR [ebp+0x8]
  78a500  fstp   DWORD PTR ds:0x107ba70
  ...                                       ; released:
  78a543  mov    BYTE PTR ds:0x107ba5b,0x0
  78a552  mov    ecx,0xf5e970               ; fVanityModeDelay
  78a557  call   0x401eb0
  78a55c  fld    DWORD PTR ds:0x107ba70
  78a562  fld    DWORD PTR [eax]
  78a564  fcompp
  ...
  78a5ca  mov    BYTE PTR ds:0x107ba67,0x0
  78a5d1  fst    DWORD PTR ds:0x107bdb8     ; orbit angles back to 0
  78a5d7  fstp   DWORD PTR ds:0x107bdc0
  ```
  The stick while the button is held, in the look code:
  ```
  77c03d  mov    DWORD PTR [esp+0x24],eax   ; Y, to [esp+0x1c] after two pushes
  77c056  mov    eax,0x66666667             ; X / 5
  77c05b  imul   ecx
  77c05d  sar    edx,1
  77c066  mov    DWORD PTR [esp+0x18],edi   ; X / 5
  77c073  mov    eax,ebx                    ; Y as read
  77c083  cmp    ecx,eax                    ; |Y| against |X / 5|
  77c085  jle    0x77c092
  77c087  xor    edi,edi                    ; Y larger: X = 0
  77c089  mov    DWORD PTR [esp+0x18],edi
  77c08d  jmp    0x77c272
  77c092  mov    DWORD PTR [esp+0x1c],0x0   ; else Y = 0
  ```
  X / 5 then goes through the ordinary stick scaling. Its length is 6553 / 32767 = 0.2 at full stick; multiplied by itself `iXenonHorizLookAccel` (2) times that is 0.04, so the minimum applies:
  ```
  77c1ae  fld    DWORD PTR ds:0x107babc     ; fXenonMinLookSpeed, 0.05
  77c1b8  fld    DWORD PTR ds:0x107bbb0     ; fXenonHorizLookSpeed, 1500
  ...
  77c204  fld    DWORD PTR [esp+0x7c]       ; frame time
  77c20e  call   0xc00690                   ; ftol: whole number, toward 0
  ```
  Defaults from the initialisers (`cf9240: fld DWORD PTR ds:0xdb91dc` = 0.05, `cf9270: fld DWORD PTR ds:0xdc22f0` = 1500, `cf92d0: push 0x2`); this install's `FalloutPrefs.ini` also has 1500.
  The camera code adds the angles to the player's heading and pitch, `0x0107BA1C` and `0x0107BA14` (see "Look heading read"):
  ```
  77dc6d  fld    DWORD PTR ds:0x107bdc0
  77dc73  fadd   DWORD PTR ds:0x107ba1c
  ...
  77dcd0  fld    DWORD PTR ds:0x107bdb8
  77dcd6  fadd   DWORD PTR ds:0x107ba14
  ```
  Settings, with `pefile` (vtable, value, name): `0x00F5E970` 0.25 "fVanityModeDelay", `0x00F5E9D0` 30.0 "fVanityModeXMult", `0x00F5E9DC` 10.0 "fVanityModeYMult". Other writes: `76cc37` and `76cc68`, in `0x0076CC20`, which clears all three flags
  In game on 2026-12-20, the maintainer held Toggle POV: the mouse circled the camera left and right and did nothing up and down; the stick's up and down zoomed, and its left and right did nothing
- Open: why the stick's X does not turn the orbit camera in game; not needed by the plugin. The game was locked at 60 frames per second, where the stick should circle at about 30 degrees per second. Running `0x0077BFF7`-`0x0077C276` and `0x0077C45E`-`0x0077C490` in an emulator (Unicorn) gives the same: full X turns 0.5 degrees per frame at 60 and 0 at 80, and X with Y at 9000, past the dead zone, turns 0. Not measured: the frame time and the stick values the game has at that moment

### Auto vanity mode

- Kind: address
- Value: `0x0107BA64`, a byte: the orbit camera started by itself, because nothing was pressed for `fVanityModeAutoDelay` (`0x00F5E9F4`, 30 s; counted in `0x0107BA6C`). The camera then moves on its own, with the angles in `0x0107BB80` and `0x0107BB78`. `bDisableAutoVanityMode:General` turns it off. The look handler returning 1, which it does when X, Y or the wheel is not 0, resets the count and ends the mode. The look hook changes X and Y before that test, so with the plugin mouse movement (gyro included) counts as input here, like the stick
- Status: verified (the code; in game on 2026-12-20, that the mode starts by itself and that mouse movement ends it)
- Found: 2026-12-20, objdump, `pefile` (setting names)
- Evidence: the look handler's result, and its use in `0x00788350`:
  ```
  77c64d  test   edi,edi                    ; X
  77c651  test   esi,esi                    ; Y
  77c655  cmp    DWORD PTR [esp+0x1c],esi   ; wheel
  77c659  je     0x77c660
  77c65b  mov    BYTE PTR [esp+0x12],0x1    ; returned in al
  ...
  7889d3  call   0x77b3a0
  7889d8  test   al,al
  7889da  je     0x7889e1
  7889dc  mov    BYTE PTR [esp+0x1a],0x1    ; there was input
  ...
  78a995  cmp    BYTE PTR ds:0x107ba64,0x0
  78a99c  je     0x78aa5d
  78a9a2  cmp    BYTE PTR [esp+0x1a],0x0
  78a9a7  jne    0x78aa51                   ; 78aa53: call 0x76cc20, end
  ...
  78aa6a  cmp    BYTE PTR [esp+0x1a],0x0
  78aa6f  je     0x78aa75
  78aa71  fldz                              ; input: count from 0
  78aa75  fld    DWORD PTR ds:0x107ba6c
  78aa7b  fadd   DWORD PTR [ebp+0x8]
  78aa7e  cmp    BYTE PTR ds:0x107bc64,0x0  ; bDisableAutoVanityMode
  78aa85  fstp   DWORD PTR ds:0x107ba6c
  78aa8d  mov    ecx,0xf5e9f4               ; fVanityModeAutoDelay
  ...
  78aae8  mov    BYTE PTR ds:0x107ba64,0x1
  78aaef  mov    BYTE PTR ds:0x107ba5b,0x1
  ```
  Setting initialiser: `cf93c2: push 0xe18fa8` ("bDisableAutoVanityMode:General"), `cf93c7: mov ecx,0x107bc60`
  In game on 2026-12-20 the mode still started with the gyro always on and the controller lying on a desk
- Open: whether a gyro held in the hand, never quite still, keeps this mode from starting. Expected from the code, not reported from a test

### Control names

- Kind: address
- Value: `0x0106A330`, 28 pointers to the names of the game's controls, indexed by control number: 13 is "Toggle POV", 16 is "Vats". The same number indexes the bindings in `OSInputGlobals`: keyboard `+0x1B94`, mouse `+0x1BB0`, gamepad `+0x1BE8`. The default gamepad button for control 13 is the left shoulder button
- Status: verified
- Found: 2026-12-20, objdump, `pefile` (strings and jump table)
- Evidence: the binding loader uses one index for the names and the bindings:
  ```
  be8f50  mov    ecx,DWORD PTR [esi*4+0x106a330]
  ...
  be8f97  mov    BYTE PTR [edi+esi*1+0x1b94],cl
  be8f9e  mov    BYTE PTR [edi+esi*1+0x1bb0],dl
  be8fa5  mov    BYTE PTR [edi+esi*1+0x1be8],al
  be8fac  add    esi,0x1
  be8faf  cmp    esi,0x1c
  ```
  `pefile`: `0x0106A364` (13) → "Toggle POV", `0x0106A370` (16) → "Vats". The control getter reads the same gamepad table: `be97c7: mov al,BYTE PTR [ebx+esi*1+0x1be8]`.
  Default button: `be8a5b: mov BYTE PTR [ecx+0x1bf5],0xf` (`0x1BE8` + 13). Code 15 goes through the table at `0x00BE83C8` to `be8395: mov eax,0x100`, which is `XINPUT_GAMEPAD_LEFT_SHOULDER` (`Xinput.h:89`)
- Open: nothing the plugin needs

### Actor fade state

- Kind: signature
- Value: `int __thiscall GetFadeState(this)` (name ours), vtable `+0x608` of `HighProcess` (`0x00E15224`): `0x0073BAC0`, which returns `[this+0x3DC]`. 0 is the resting state. The orbit branch of the look code is only taken when it is 0; else the look turns the player as usual
- Status: verified (the getter); unverified (that it is a fade: `0x007392E0` moves the float at `+0x3E0` between 0 and 1 over `fPlayerTeleportFadeSeconds` or `fActorTeleportFadeSeconds`, depending on whether the actor is the player)
- Found: 2026-12-20, objdump, `pefile` (vtable by RTTI name, setting names)
- Evidence:
  ```
  77c44d  mov    ecx,DWORD PTR [ebp+0x60]   ; the player's process
  77c452  mov    eax,DWORD PTR [edx+0x608]
  77c458  call   eax
  77c45a  test   eax,eax
  77c45c  jne    0x77c4bb                   ; not 0: ordinary turn
  ...
  73bac0  mov    eax,DWORD PTR [ecx+0x3dc]
  73bac6  ret
  ...
  73932f  cmp    edi,ecx                    ; is it the player?
  739333  fdiv   DWORD PTR ds:0xf5e3a4      ; fPlayerTeleportFadeSeconds, 0.001
  73933b  fdiv   DWORD PTR ds:0xf5e398      ; fActorTeleportFadeSeconds, 0.5
  ...
  73936f  fld    DWORD PTR [esi+0x3e0]      ; state 2
  739375  fsub   DWORD PTR [esp+0x10]
  ```
- Open: what states 5 and 6 are. Not needed by the plugin

### Look turn scale

- Kind: address
- Value: the zoom factor f, and where the look code applies it. f is the field of view (FOV) last set on the world scene graph (the float at `[*0x0107A224 + 0xBC]`, "SceneGraph current field of view") divided by the `fDefaultWorldFOV` setting (the float at `0x0116DA00`, "Field of view settings"), and never more than 1. With `fMouseSensitivity` at `0x0107BCE0`, the turns in radians are:
  - heading, passed to `0x00765400`: X × `fMouseSensitivity` × f. Only in sit state 0 (vtable `+0x214` of the player, in `ebp`). In state 4, seated, X takes another path, without f (see "Seated heading")
  - pitch, passed to `0x007654D0`: Y × `fMouseSensitivity` × f
- Why f is not 1 unzoomed: the first guess was that it is, but runtime check 1 read 0.733333. In first person the last FOV set in a frame is the one for the first-person model (arms and weapon), 55 in this install's `FALLOUT.INI`, and 55/75 = 0.733333. With no first-person model drawn it is the world's FOV, so f is 1 unzoomed. By the code that is the case in third person, which has not been measured
- The FOV settings matter: f changes with `fDefaultWorldFOV` and `fDefault1stPersonFOV`, and with the `SetCameraFOV` console command, which writes both. The plugin reads both floats each frame, so with `bMouseIgnoreZoom=1` it cancels f whatever they are. With `bMouseIgnoreZoom=0`, dots per 360 change with these settings
- Status: verified (the arithmetic by disassembly; the formula and the radians by the runtime checks below)
- Found: 2026-12-20, objdump
- Evidence:
  ```
  77c3dc  fld    DWORD PTR ds:0x116da00
  77c3e2  mov    ecx,DWORD PTR ds:0x107a224
  77c3e8  fstp   DWORD PTR [esp+0x2c]
  77c3ec  fld    DWORD PTR [ecx+0xbc]
  77c3f2  fstp   DWORD PTR [esp+0x30]
  77c3f6  fld1
  77c3f8  fstp   DWORD PTR [esp+0x20]       ; f = 1
  77c3fc  fld    DWORD PTR [esp+0x30]
  77c400  fld    DWORD PTR [esp+0x2c]
  77c404  fcom   st(1)
  77c408  test   ah,0x41
  77c40b  jne    0x77c415                   ; [0x116da00] <= [ecx+0xbc]: keep 1
  77c40d  fdivp  st(1),st
  77c40f  fstp   DWORD PTR [esp+0x20]       ; f = [ecx+0xbc] / [0x116da00]
  ...
  77c4ce  fild   DWORD PTR [esp+0x18]       ; X
  77c4db  fmul   DWORD PTR ds:0x107bce0     ; fMouseSensitivity
  77c4e1  fstp   DWORD PTR [esp+0x80]
  77c534  mov    edx,DWORD PTR [ebp+0x0]
  77c537  mov    eax,DWORD PTR [edx+0x214]
  77c53d  call   eax
  77c53f  cmp    eax,0x4
  77c5ab  test   eax,eax
  77c5ad  jne    0x77c61c                   ; not 0: no heading turn
  77c5b9  fld    DWORD PTR [esp+0x80]       ; X * sens stays on the FPU stack
  ...                                       ; (77c5c0-77c5fd: |X*sens| / (sens*const) to 0xf6ea2c, popped)
  77c5ff  fmul   DWORD PTR [esp+0x20]       ; * f
  77c617  call   0x765400
  77c620  fild   DWORD PTR [esp+0x14]       ; Y
  77c627  fmul   DWORD PTR ds:0x107bce0     ; fMouseSensitivity
  77c62d  fmul   DWORD PTR [esp+0x24]       ; * f (0x20 + the push at 77c624)
  77c642  call   0x7654d0
  ```
- Runtime check 1, 2026-12-20: the formula holds. With the tuning log on (`bTuningLog=1`, `fMouseScaleX` 1, `fMouseSensitivity` 0.002), full circles were turned with the right stick still: unzoomed, then scoped with the assault rifle, then with a scoped sniper rifle. "Computed" is 2π / (fMouseScaleX × fMouseSensitivity × f); "measured" is counts per 2π of change in the heading read through "Look heading read". Lines where f stayed the same during the turn:
  ```
  tuning: full turn: measured 4284.0 dots per 360 (4286 counts, 360.2 degrees); computed 4284.0 (fMouseSensitivity 0.002, fMouseScaleX 1, zoom factor 0.733333)
  tuning: full turn: measured 4284.0 dots per 360 (4568 counts, 383.9 degrees); computed 4284.0 (fMouseSensitivity 0.002, fMouseScaleX 1, zoom factor 0.733333)
  tuning: full turn: measured 9426.1 dots per 360 (9431 counts, 360.2 degrees); computed 9424.8 (fMouseSensitivity 0.002, fMouseScaleX 1, zoom factor 0.333333)
  tuning: full turn: measured 9433.1 dots per 360 (9452 counts, 360.7 degrees); computed 9424.8 (fMouseSensitivity 0.002, fMouseScaleX 1, zoom factor 0.333333)
  ```
  Measured and computed agree within 0.1%, so the turn is in radians and the formula holds. f observed: 0.733333 unzoomed (all five unzoomed lines), 0.333333 with the sniper scope, about 0.508 at the end of one turn with the assault rifle scope (that turn's f changed during it, so its measured value is a mix). The last line of the run had f 1 at its end, while zooming in or out (not known which)
- Runtime check 2, 2026-12-20: f read at the look hook is the f the game applies in that frame. Same settings, with `bMouseIgnoreZoom=1`: the look hook divides the mouse counts by f, read at the hook the way above, before it adds them. If f is what the game multiplies the turn by in the same frame, every turn takes 2π / (fMouseScaleX × fMouseSensitivity) = 3141.6 counts whatever the zoom. Full circles were turned with no weapon, aiming a pistol, an assault rifle and a scoped sniper rifle; all 13 lines measured 3136.5 to 3144.6:
  ```
  settings: fMouseScaleX=1 fMouseScaleY=1 bMouseIgnoreZoom=1 bTuningLog=1
  tuning: full turn: measured 3141.6 dots per 360 (3179 counts, 364.3 degrees); computed 3141.6 (fMouseSensitivity 0.002, fMouseScaleX 1, zoom factor 0.733333)
  tuning: full turn: measured 3141.4 dots per 360 (3142 counts, 360.1 degrees); computed 3141.6 (fMouseSensitivity 0.002, fMouseScaleX 1, zoom factor 0.508444)
  tuning: full turn: measured 3141.5 dots per 360 (3142 counts, 360.1 degrees); computed 3141.6 (fMouseSensitivity 0.002, fMouseScaleX 1, zoom factor 0.488889)
  tuning: full turn: measured 3136.5 dots per 360 (3143 counts, 360.7 degrees); computed 3141.6 (fMouseSensitivity 0.002, fMouseScaleX 1, zoom factor 0.333333)
  ```
  So the f read at the hook is the factor the game applies in that frame, also while it changes (the turns where it changed during the circle measured 3141.7 to 3144.6)
- Check against the game data, 2026-12-20: f matches the weapons' sight FOV. This compares the sight FOV of each weapon, read from `Fallout3.esm` (`WEAP` record, `DNAM` + 28), against the f logged in game. Aiming with the first-person model drawn gives sight / 75 × 55 / 75 ("Player field of view"); with it hidden, sight / 75:
  ```
  f logged   data                               predicted
  0.733333   no weapon                          55 / 75           = 0.733333
  0.508444   WeapAssaultRifle, sight 52         52 / 75 * 55 / 75 = 0.508444
  0.488889   a weapon with sight 50             50 / 75 * 55 / 75 = 0.488889
  0.333333   WeapSniperRifle, sight 25, scope   25 / 75           = 0.333333
  ```
  Which weapon gave 0.488889 was not written down; in `Fallout3.esm` only `WeapDartGun` has 50. That the scope hides the first-person model is inferred from the sniper rifle's value (with the model drawn it would be 0.244444)
- Open: nothing the plugin needs. Not measured in game: f in third person, and f with other FOV settings

### Field of view settings

- Kind: address
- Value: INI settings, each a vtable, a value (float, `+4`) and a name (`+8`): `fDefaultFOV:Display` at `0x0116D9F0`, `fDefaultWorldFOV:Display` at `0x0116D9FC` (value at `0x0116DA00`), `fDefault1stPersonFOV:Display` at `0x0116DA08` (value at `0x0116DA0C`). All three default to 75
- Status: verified (names, layout and defaults)
- Found: 2026-12-20, objdump, `pefile` (strings and constants)
- Evidence: the initializers, and the constructor they share:
  ```
  d82e50  fld    DWORD PTR ds:0xdcd610      ; 75.0
  d82e5a  push   0xe8abd8                   ; "fDefaultWorldFOV:Display"
  d82e5f  mov    ecx,0x116d9fc
  d82e64  call   0x430ff0
  ...
  d82e80  fld    DWORD PTR ds:0xdcd610      ; 75.0
  d82e8a  push   0xe8abf4                   ; "fDefault1stPersonFOV:Display"
  d82e8f  mov    ecx,0x116da08
  d82e94  call   0x430ff0

  431013  mov    esi,ecx
  431019  mov    eax,DWORD PTR [esp+0x20]
  43101d  fld    DWORD PTR [esp+0x24]
  431021  fstp   DWORD PTR [esi+0x4]        ; value
  431024  mov    DWORD PTR [esi+0x8],eax    ; name
  ```
  `SetCameraFOV` (command table entry at `0x00F53430`: name `0xDDF2EC`, help "Change the camera's field of view (in deg): default 75", handler `0x005338C0`) writes both values and the player's two fields:
  ```
  5339da  call   0xaaeaf0                   ; *0x107a224: set the FOV
  5339f5  fst    DWORD PTR [eax+0x5d0]      ; eax = *0x107a104, the player
  533a08  fst    DWORD PTR [ecx+0x5d4]
  533a10  fstp   DWORD PTR ds:0x116da0c     ; fDefault1stPersonFOV
  533a16  fstp   DWORD PTR ds:0x116da00     ; fDefaultWorldFOV
  ```
  In this install `FALLOUT.INI` has `fDefaultFOV=75.0000` and `fDefault1stPersonFOV=55.0000`, and no `fDefaultWorldFOV`, so that one is 75
- Open: nothing the plugin needs

### SceneGraph current field of view

- Kind: address and offset
- Value: `0x0107A224` holds a pointer to the world `SceneGraph`; the float at `+0xBC` is the FOV last set on it, in degrees
- Status: verified
- Found: 2026-12-20, objdump, `pefile` (RTTI)
- Evidence: the object is built with the name "World" and a vtable whose RTTI name is `.?AVSceneGraph@@` (type descriptor `0xF6DFF0`):
  ```
  6e9c12  push   0xe1132c                   ; "World"
  6e9c19  call   0x6ef3f0
  6e9c1e  mov    edi,eax
  6e9c51  mov    DWORD PTR ds:0x107a224,edi

  6ef409  mov    DWORD PTR [esi],0xe12164   ; in 0x6ef3f0
  ```
  `0x00AAEAF0` sets the FOV. It stores its first argument in `+0xBC`, unless its third argument (another camera) is not null, and turns it from degrees to radians:
  ```
  aaeaf0  fld    DWORD PTR [esp+0x4]
  aaeafa  mov    edi,DWORD PTR [esp+0x48]   ; third argument
  aaeb00  cmp    edi,ebx                    ; ebx = 0
  aaeb02  mov    ebp,ecx
  aaeb04  jne    0xaaeb48
  aaeb42  fst    DWORD PTR [ebp+0xbc]
  ```
  In a frame it is called with the player's world FOV (`+0x5D0`) and then, by the first-person pass `0x006E6A40`, with the first-person FOV (`+0x5D4`) last:
  ```
  6e6a69  mov    ebp,DWORD PTR ds:0x107a224
  6e6a7d  mov    DWORD PTR [esp+0x24],ebp
  ...
  6e705e  fld    DWORD PTR [edx+0x5d0]      ; edx = *0x107a104
  6e7073  mov    ecx,DWORD PTR ds:0x107a224
  6e707c  call   0xaaeaf0
  ...
  6e71a9  fld    DWORD PTR [eax+0x5d4]      ; eax = *0x107a104
  6e71b6  mov    ecx,DWORD PTR [esp+0x30]   ; the pointer saved at 6e6a7d (4 pushes)
  6e71bd  call   0xaaeaf0
  ```
  The render function `0x006EC4E0` skips that pass when bit 0 of the first-person node's flags (`+0x30`) is set (our reading: the node is hidden):
  ```
  6ec4fa  push   0x1
  6ec500  call   0x76ff40                   ; with 1: returns player+0x5f0
  6ec505  mov    bl,BYTE PTR [eax+0x30]
  6ec508  and    bl,0x1
  6ec57d  test   bl,bl
  6ec583  jne    0x6ec5a2                   ; -> bl = 0
  6ec5bc  test   bl,bl
  6ec5be  je     0x6ec5fa                   ; past the call
  6ec5f3  call   0x6e6a40
  ```
- Open: nothing the plugin needs

### Player field of view

- Kind: offset
- Value: in the player object (`*0x0107A104`), the float at `+0x5D0` is the current world FOV and the one at `+0x5D4` the current first-person FOV. The plugin does not use them; they say where the zoom in f comes from
- Status: verified (the arithmetic, and the match with the logged f in "Look turn scale"); unverified (the meaning of the states tested)
- Found: 2026-12-20, objdump
- Evidence: `0x00777DB0` moves both towards a target each frame. Aiming, the world target is the weapon's sight FOV and the first-person target is sight / world × first-person:
  ```
  777e10  fld    DWORD PTR ds:0x116da00     ; fDefaultWorldFOV
  777e1b  fstp   DWORD PTR [esp+0x18]
  777e1f  fld    DWORD PTR ds:0x116da0c     ; fDefault1stPersonFOV
  777e31  fstp   DWORD PTR [esp+0x20]
  777e90  fld    DWORD PTR [esi+0x110]      ; esi = the weapon
  777e96  fstp   DWORD PTR [esp+0x1c]
  777f8b  fld    DWORD PTR [esp+0x1c]
  777f8f  fst    DWORD PTR [esp+0x10]       ; world target
  777f93  fdiv   DWORD PTR [esp+0x18]
  777f97  fmul   DWORD PTR [esp+0x20]
  777f9b  fstp   DWORD PTR [esp+0x14]       ; first-person target
  ```
- Lead: `vendor/fose/src/fose/fose/GameForms.h:2287` (`sightFOV`, `0x110` in the weapon)
- Open: nothing the plugin needs

### Look heading read

- Kind: signature
- Value: `float __thiscall GetHeading(this, int)`, at vtable `+0x2BC` of the look handler's `this`, which is in `ebp` at the look hook site (`0x0077C276`) and through all of case 0. The look code calls it with 0, the result comes back on the FPU stack, and the callee pops its one argument. `0x00765400` turns the heading by adding to that value and passing it to vtable `+0x2C4`, so a read at the next frame's hook gives the heading after this frame's turn. The look code also stores the read in `0x0107BA1C` (and pitch from `[this+0x20]`, via `0x00765430`, in `0x0107BA14`). The plugin does not use that copy: `0x007868C7` writes it again right after one caller's call to the look handler, so how old it is depends on the caller
- Status: verified (the calling convention, `ebp` = `this`, the stores, and at runtime that the value is the heading in radians: see the runtime check in "Look turn scale")
- Found: 2026-12-20, objdump, `pefile` (constants)
- Evidence:
  ```
  77b3b0  mov    ebp,ecx                    ; look handler entry: this
  ...                                       ; no write to ebp in 77bfb8-77c617
  77c419  mov    edx,DWORD PTR [ebp+0x0]
  77c41c  mov    eax,DWORD PTR [edx+0x2bc]
  77c422  push   0x0
  77c424  mov    ecx,ebp
  77c426  call   eax
  77c428  fstp   DWORD PTR ds:0x107ba1c
  77c42e  mov    ecx,ebp
  77c430  call   0x765430                   ; fld [ecx+0x20]; ret
  77c435  fstp   DWORD PTR ds:0x107ba14
  ```
  The callee pops the argument: in `0x00765400`, after `push esi; push edi` and the call, the function's own argument is read at `[esp+0xc]`, so the `push 0x0` is gone:
  ```
  765400  push   esi
  765401  push   edi
  765402  mov    esi,ecx
  765404  mov    edi,DWORD PTR [esi]
  765406  mov    eax,DWORD PTR [edi+0x2bc]
  76540c  push   0x0
  76540e  call   eax
  765410  fadd   DWORD PTR [esp+0xc]         ; + turn
  765414  mov    edx,DWORD PTR [edi+0x2c4]
  765428  call   edx                        ; set
  ```
  The other caller that writes the copy:
  ```
  7868b3  call   0x77b3a0                   ; look handler
  7868b8  mov    edx,DWORD PTR [ebp+0x0]
  7868bb  mov    eax,DWORD PTR [edx+0x2bc]
  7868c1  push   0x0
  7868c5  call   eax
  7868c7  fstp   DWORD PTR ds:0x107ba1c
  ```
  Radians, a lead: the pitch setter `0x00765440` clamps against `0xE17CA0`/`0xE17CA4` (`pefile`: -1.5533431 and 1.5533431, ±89° in radians) and, in some states, 40.0 (`0xF5EB78`) × 0.0174532924 (`0xDC2DF0`, π/180)
- What it returns: for the player, slot `+0x2BC` is `0x0076D250`: the heading field `+0x28` plus the seated heading `+0x640`, wrapped to [0, 2π). See "Actor pitch and heading" and "Seated heading"
- Open: nothing the plugin needs

### Actor pitch and heading

- Kind: offset
- Value: in the look handler's `this`, the player: pitch is the float at `+0x20`, positive looking down; heading is the float at `+0x28`, positive turning right. Both are in radians. `+0x24` is the third angle, Y. The functions, all `__thiscall`:
  - `0x00765430` `float GetPitch(this)`: returns `+0x20`
  - `0x00765440` `void SetPitch(this, float)`: clamps to ±1.5533431 (±89°) and stores with `0x004E8710`. In sit states 1 to 5 the upper limit is `fSittingMaxLookingDown` (`0x00F5EB78`, 40 degrees)
  - `0x007654D0` `void AddPitch(this, float)`
  - `0x0076D250`, player's vtable `+0x2BC`, `float GetHeading(this, int)`; `0x006F9DC0` is the one for other actors, and returns `+0x28`
  - `0x006F7190`, vtable `+0x2C4`, `void SetHeading(this, float)`: does nothing unless `[this+0xFC]` is 0 or 4, then goes to `0x00765230`, which wraps the value and stores it with `0x004E8750`, or in some states returns without storing (vtable `+0x230` not 0, among others)
  - `0x00765400` `void AddHeading(this, float)`: get, add, set

  Names are ours
- Range of the heading: [0, 2π). `0x00475910` does the wrap: it adds 2π once to a negative value, then takes the remainder by 2π. A value below -2π would stay negative; one frame's turn does not get there
- Status: verified (disassembly); the heading also at runtime ("Look turn scale")
- Found: 2026-12-20, objdump, `pefile` (constants, names, vtable by RTTI name)
- Evidence: the console command `GetAngle` names the fields. Its entry at `0x00F54CB8` (name string "GetAngle") has the handler `0x00522A90`, which calls `0x0050ECF0` with the axis letter:
  ```
  50ecfb  mov    ecx,DWORD PTR [eax+0x20]
  50ecfe  mov    edx,DWORD PTR [eax+0x24]
  50ed01  mov    eax,DWORD PTR [eax+0x28]
  50ed04  mov    DWORD PTR [esp],ecx
  50ed0b  mov    DWORD PTR [esp+0x8],eax
  50ed11  sub    eax,0x58                   ; 'X'
  50ed14  mov    DWORD PTR [esp+0x4],edx
  50ed1c  je     0x50ed34
  50ed1e  sub    eax,0x1                    ; 'Y'
  50ed21  je     0x50ed2e
  50ed23  sub    eax,0x1                    ; 'Z'
  50ed28  fld    DWORD PTR [esp+0x8]        ; Z: +0x28
  50ed34  fld    DWORD PTR [esp]            ; X: +0x20
  50ed37  fmul   QWORD PTR ds:0xdcd110      ; 57.29578, radians to degrees
  ```
  `SetAngle` (entry `0x00F54CE0`, handler `0x00532550`) multiplies by π/180 and calls the three stores, through `0x00522B50`: X `522bae: call 0x4e8710`, Y `522b9d: call 0x4e8730`, Z `522b8c: call 0x4e8750`.

  `this` is the player: one caller of the look handler loads the player pointer itself (`695b7f: mov ecx,DWORD PTR ds:0x107a104`, `695b88: call 0x77b3a0`), and another is the player's per-frame update (`0x00788350`, slot `+0x2F8` of the `PlayerCharacter` vtable `0x00E18114`; `788382: mov ebx,ecx`, `7889ce: mov ecx,ebx`, `7889d3: call 0x77b3a0`). In that vtable, `+0x2BC` is `0x0076D250` and `+0x2C4` is `0x006F7190`.

  The pitch clamp and store:
  ```
  765441  fld    DWORD PTR ds:0xe17ca4      ; upper limit 1.5533431
  765456  call   edx                        ; vtable +0x100: 1 for the player (52a5e0: mov al,0x1)
  765466  call   edx                        ; vtable +0x214, the sit state
  765468  add    eax,0xffffffff
  76546b  cmp    eax,0x4
  76546e  ja     0x765480                   ; not 1 to 5: keep the limit
  765470  fld    DWORD PTR ds:0xf5eb78      ; fSittingMaxLookingDown, 40
  765476  fmul   QWORD PTR ds:0xdc2df0      ; pi/180
  765480  fld    DWORD PTR ds:0xe17ca0      ; lower limit -1.5533431
  ...
  4e8719  fstp   DWORD PTR [ecx+0x20]
  ```
  The setting's name at `0x00F5EB7C` is "fSittingMaxLookingDown", and it is the upper limit: so positive is down.

  The heading store, and the wrap (`0xDC0760` is 2π, 6.2831855):
  ```
  76529a  call   0x475910                   ; wrap
  765363  call   0x4e8750                   ; stores +0x28, wraps again

  475910  fldz
  475912  fld    DWORD PTR [esp+0x4]
  475916  fcom   st(1)
  47591c  test   ah,0x5
  47591f  fld    QWORD PTR ds:0xdc0760      ; 2pi
  475925  jp     0x47594b                   ; not negative
  475927  fadd   st(1),st                   ; negative: + 2pi
  475935  call   0xc0345a                   ; fmod
  47594b  fcom   st(1)
  47594f  test   ah,0x41
  475952  jp     0x47596a                   ; below 2pi: return as it is
  475954  call   0xc0345a
  ```
  Positive heading is right: the look code adds X to it, and moving the mouse right (positive X) turns the camera right in game
- Runtime: the first read of the 2026-12-20 test, `tuning: first frame: heading 3.14159`, is inside this range. The tuning log does not depend on the range: it wraps each frame's change into (-π, π]
- Lead: `vendor/fose/src/fose/fose/GameObjects.h:66` (`rotX, rotY, rotZ`, `0x020`)
- Open: nothing the plugin needs

### Seated heading

- Kind: offset
- Value: the float at `+0x640` in the player: how far, in radians, the player looks to the side of the way the seat faces. In sit state 4 the look code adds X × `fMouseSensitivity` to it and clamps it to ±π/2, and does not turn the heading field `+0x28`. The zoom factor f is not applied to X here
- Sit state: vtable `+0x214`, `0x0070C8C0`, returns `[this+0x19C]`. 4 is seated: the console command `GetSitting` (entry `0x00F56450`) returns 3 for it
- Status: verified (disassembly; in game on 2026-12-20, that the uncorrected mouse turned faster seated than standing, and that leaving X undivided fixes it)
- Found: 2026-12-20, objdump, `pefile` (constants, command table)
- Evidence:
  ```
  77c53d  call   eax                        ; vtable +0x214
  77c53f  cmp    eax,0x4
  77c542  jne    0x77c5ab
  77c544  fld    DWORD PTR [esp+0x80]       ; X * fMouseSensitivity
  77c54b  fadd   DWORD PTR [ebp+0x640]
  77c55f  fst    DWORD PTR [ebp+0x640]
  77c565  fcom   QWORD PTR ds:0xe01368      ; -pi/2
  77c574  fld    DWORD PTR ds:0xdb8850      ; -pi/2
  77c57c  fcomp  QWORD PTR ds:0xdce6b8      ; pi/2
  77c589  fld    DWORD PTR ds:0xdc076c      ; pi/2
  77c58f  fstp   DWORD PTR [ebp+0x640]
  77c5a9  jmp    0x77c61c                   ; past the * f at 77c5ff, to Y

  76d256  call   0x6f9dc0                   ; the player's GetHeading: +0x28
  76d25f  fld    DWORD PTR [esi+0x640]
  76d266  fadd   DWORD PTR [esp+0x8]
  76d275  call   0x475910                   ; wrap
  ```
  `GetSitting`, `0x0050F9D0`: `50f9fc: call edx` (vtable `+0x214`), `50fa08: jmp DWORD PTR [eax*4+0x50fa5c]` after subtracting 1; the table (`pefile`) sends state 4 to `0x0050FA15`, which adds 1 three times
- What this means for the plugin: with `bMouseIgnoreZoom=1` the look hook divides the mouse counts by f, because the game multiplies by it. Seated, the game does not do that for X, so dividing made the mouse turn 1/f times as far sideways as standing: 1.36 times where f is 0.733 ("Look turn scale"). The maintainer saw the faster turn in game. The hook therefore reads the sit state and leaves X undivided in state 4. Y is multiplied by f as usual, and is still divided
- Lead: `vendor/xnvse/nvse/nvse/GameProcess.h:983` (`kSitSleepState_Sitting = 0x4`)
- Open: nothing the plugin needs

## Menus

How the game updates its menus and sends them gamepad input. This applies to
every menu; the map's own code is in the next section. Method: the linear
`objdump` of `.text`.

### Interface manager

- Kind: address
- Value: `0x01075B24`, a pointer to the interface manager, the object that updates the menus and the cursor. The object is 0x554 bytes. Its update, once a frame, is `0x006275F0` (`__thiscall`, no stack arguments)
- Status: verified
- Found: 2026-12-21, objdump
- Evidence: the object is created, its constructor is `0x006218A0`, and the pointer stored:
  ```
  629b46  push   0x554
  629b50  call   0x86b930                   ; alloc
  629b61  mov    ecx,eax
  629b63  call   0x6218a0                   ; constructor
  629b76  mov    DWORD PTR ds:0x1075b24,ecx
  ```
  The update is reached through `0x00619230`, which the game's frame function `0x006EDBE0` calls at `6edf7b` or `6ee09d`:
  ```
  619230  mov    ecx,DWORD PTR ds:0x1075b24
  619236  test   ecx,ecx
  619238  je     0x619244                   ; return
  61923a  cmp    BYTE PTR [ecx],0x0
  61923d  je     0x619244
  61923f  jmp    0x6275f0
  ```
  The only direct call, `0x006198D6`, is in a loop that handles Windows messages, polls the input and updates the menus until `0x00F6A35D` is no longer `0xFF`
- Lead: `vendor/fose/src/fose/fose/GameInterface.cpp:38` (`g_interfaceManager`)
- Open: nothing the plugin needs

### Menu gamepad dispatch

- Kind: signature
- Value: `0x00626070`, `void __thiscall(this, int code)`, `this` is the interface manager. Sends gamepad input to the menus
- Status: verified
- Found: 2026-12-21, objdump
- Evidence: both callers are in the interface manager's update. The first passes 0 (`62881b: push ebx`, `62881e: call 0x626070`), in gamepad mode while "Cursor active byte" is 0. It first calls slot `+0x38` of every visible menu with -1, and returns if one says true. Only then does it read the buttons ("Menu button reader") and call the active menu again, also when no button is pressed. A released button goes to slot `+0x3C` instead:
  ```
  6260f3  push   0xffffffff
  6260f5  push   ebp
  6260f6  call   0x6240c0                   ; calls slot +0x38
  6260fb  test   al,al
  6260fd  jne    0x6268b5                   ; return
  ...
  626196  call   0x622a80                   ; button code to ebx
  ...
  626200  push   ebx
  62620b  push   eax
  62620e  call   0x6240c0
  ```
  The second caller, `0x00628BF5`, runs in a frame where a key the menus use, such as an arrow key, was pressed on the keyboard, and passes that key's code (1 to 4, `0xF` and others). It does not test for gamepad mode. Confirmed in game on 2026-12-21 with the controller active: left and right change the map's tabs, and Page Up and Page Down do the same as the bumpers. In gamepad mode the handler then gets -1 twice in that frame, so the map hook adds the mouse movement twice
- Open: nothing the plugin needs

### Menu button reader

- Kind: signature
- Value: `0x00622A80`, `int __thiscall(this, ...)`, three stack arguments, `this` is the interface manager. Returns the menu code of a gamepad button, or 0 when none was pressed or released: 9 is A, `0xA` is B. It works on the interface manager's own copy of the pad state: `0x01075B10` is the current `XINPUT_STATE`, `0x01075B00` the one from the frame before
- Status: verified (the codes for A and B, and the pad state)
- Found: 2026-12-21, objdump, `Xinput.h` (`XINPUT_GAMEPAD_A` is `0x1000`, `XINPUT_GAMEPAD_B` is `0x2000`)
- Evidence: `0x01075B14` is `wButtons`, 4 bytes into the current state, and `0x01075B04` is the older copy:
  ```
  622ace  mov    esi,0x1000                 ; A
  622af8  test   esi,ecx                    ; ecx = [0x1075b14]
  622afa  je     0x622b08
  622afc  test   DWORD PTR ds:0x1075b04,esi ; last frame
  622b02  je     0x623394                   ; newly pressed
  ...
  6233a1  mov    DWORD PTR [esp+0x14],0x9
  ```
  B is tested against `0x2000` (`622b39: and edx,0x2000` on the current state, `622b43: and eax,0x2000` on the older one) and stores `0xA` (`622b57: mov DWORD PTR [esp+0x14],0xa`). The interface manager's update fills the states: `627658: mov ecx,DWORD PTR ds:0x1075b14`, `627680: mov DWORD PTR ds:0x1075b04,ecx`, then `62766e: push 0x1075b10` for `627691: call 0x7f3746` (`XInputGetState`)
- Open: the three arguments, and the codes of the other buttons. Not needed by the plugin

### Cursor active byte

- Kind: offset
- Value: `+0x7D` of the interface manager. While set, the menu cursor follows the mouse in gamepad mode too
- Status: verified
- Found: 2026-12-21, objdump
- Evidence: the cursor code `0x0061F8C0` leaves early in gamepad mode when it is 0 (unless `0x0062B5D0(1)+0x38` is above 0, `61f90a`), and takes the mouse branch when it is not (`61f99d: cmp [esi+0x7d],bl`, `61f9a0: jne 0x61f9ee`, which calls "Mouse axis getter"). The update `0x006275F0` sets it from `0x00619620` in gamepad mode (`62775d`, `62776c`, `62777a`). Outside gamepad mode it is set to 1 when `+0x0C` is not 1 (`62778b`)
- Open: which menus `0x00619620` returns true for. A lead for a mouse cursor in other menus; not used by the plugin

## Map menu

How the Pip-Boy map reads the gamepad, and where the plugin adds the mouse.
Method: the linear `objdump` of `.text`; vtables found by RTTI name with
`pefile`. Tile and trait names are from the game's `menus\main\map_menu.xml`
(in `Fallout - Misc.bsa`). Every entry was checked again on 2026-12-21 with REA
(Ghidra 12.2) on the same exe, separately from the `objdump` listing.

### MapMenu input handler

- Kind: signature
- Value: `0x0065FAB0`, `bool __thiscall MapMenu::HandleInput(int code, float)` (name ours), slot `+0x38` of `MapMenu`'s vtable `0x00E06F44`. `code` is -1 for the call made before the buttons are read, 0 for no button, 9 for A ("Menu button reader"). Returns true when it used the input
- Status: verified
- Found: 2026-12-21, objdump, `pefile`
- Evidence: it returns at once unless the map is the active menu (`0x3FF` is `kMenuType_Map`). `0x0061C490` compares against the last entry of the open menu list, so a message box on top blocks it. It then reads the sticks only in gamepad mode:
  ```
  65fab4  push   0x3ff
  65fab9  mov    esi,ecx
  65fabb  call   0x61c490
  65fac3  test   al,al
  65fac5  je     0x65ff7a                   ; return false
  ...
  65faf6  call   0x477b00                   ; IsGamepadMode
  65fafb  test   al,al
  65fafd  je     0x65fe2a                   ; skip the sticks
  ```
  Code 9 on the world map looks for the highlighted marker and clicks it with id `0x16`:
  ```
  65fe94  cmp    DWORD PTR [esi+0x70],0x1d
  65fe98  jne    0x65ff6d
  ...
  65fedb  mov    eax,DWORD PTR [esi]
  65fedd  mov    edx,DWORD PTR [eax+0xc]
  65fee0  push   ebp                        ; the marker's tile
  65fee1  push   0x16
  65fee3  mov    ecx,esi
  65fee5  call   edx
  ```
  Both returns are `ret 0x8`, so two stack arguments. The jump goes through the byte table at `0x0065FFAC`, indexed by `code - 3`: entry 6 (code 9) is 1, and entry 1 of `0x0065FF94` is `0x0065FE94`.
- Lead: `vendor/fose/src/fose/fose/GameMenus.h` (`Unk_0E`, slot `+0x38`; `kMenuType_Map`)
- Open: nothing the plugin needs

### MapMenu fields

- Kind: offset
- Value: in `MapMenu`: `+0x70` the current tab, `0x1C` local map, `0x1D` world map, up to `0x20`; `+0x74` the tile of the map being shown; `+0xC4` the marker under the crosshair, or null
- Status: verified
- Found: 2026-12-21, objdump
- Evidence: a click with id `0x1C` to `0x20` stores the id and sets the tab trait to `id - 0x1C`; the layout's `_CurrentTab` is 0 for the local and 1 for the world map:
  ```
  66824b  lea    ecx,[ebx-0x1c]             ; ebx = clicked id
  668252  fild   DWORD PTR [esp+0x1c]
  ...
  668272  mov    DWORD PTR [esi+0x70],ebx
  ```
  `+0x74` is set when a tab opens, from the local map's tile at `+0x30` or the world map's at `+0x38`: `667289: mov DWORD PTR [ecx+0x74],edx`, `6672ad: mov DWORD PTR [ecx+0x74],eax`.
  `0x0065E6E0` measures each marker's distance from the middle of the map window. It highlights the nearest one and stores it (`65e946: mov DWORD PTR [esi+0xc4],ebp`), but only a marker closer than half of trait `0xFB0` of the tile at `+0x40` counts (`65e87a`-`65e893`). With none that close it stores null
- Open: nothing

### Map stick pan

- Kind: address
- Value: `0x0065FBA8` to `0x0065FD0A` in "MapMenu input handler": the right stick moves the map
- Status: verified
- Found: 2026-12-21, objdump, `map_menu.xml`
- Evidence: the sticks are read with "Stick getter". Axis 8, the left stick's Y, zooms at `65fb25`-`65fb9a`. Axes 9 and 10, the right stick, go to `[esp+0x18]`/`ebx` and `[esp+0x14]`/`edi`, are zeroed inside a dead zone of 8689, and then:
  ```
  65fc21  mov    ecx,DWORD PTR [esi+0x70]
  65fc24  lea    eax,[ecx-0x1c]
  65fc27  cmp    eax,0x3
  65fc2a  ja     0x65fe29
  65fc30  jmp    DWORD PTR [eax*4+0x65ff84] ; 0x1C and 0x1D: 0x65fc37
  ...
  65fc42  test   ebx,ebx
  65fc44  jne    0x65fc85
  65fc46  test   edi,edi
  65fc48  jne    0x65fc85
  ...                                       ; both 0: not dragging
  65fcac  fild   DWORD PTR [esp+0x18]
  65fcb4  fmul   QWORD PTR ds:0xe068f0      ; -20.0
  65fcba  fdiv   QWORD PTR ds:0xdc8dc8      ; 32767.0
  65fccb  push   0xfee                      ; dragdeltax
  65fcd0  call   0xbef830                   ; set trait, then back to 0
  65fcd5  fild   DWORD PTR [esp+0x14]
  65fcdd  fmul   QWORD PTR ds:0xdce558      ; 20.0
  65fce3  fdiv   QWORD PTR ds:0xdc8dc8
  65fcf4  push   0xfef                      ; dragdeltay
  65fcf9  call   0xbef830
  65fcfe  mov    ecx,esi
  65fd00  mov    BYTE PTR [esp+0x13],0x1    ; return true
  65fd05  call   0x65e6e0                   ; marker under the crosshair
  ```
  A full stick therefore moves the map 20 units a frame. In the layout both maps add `dragdeltax`/`dragdeltay` to their position and clamp it at the edges; `0x00BEF830` sets the trait and then sets it to 0, so each call adds once. The game's own mouse drag writes the same two traits, through `0x00BEE190` (`62869d: push 0xfee`, `6286be: push 0xfef`). Tabs `0x1E` and `0x1F` go to `0x0065FD0F`, which scrolls a list with `edi`.
  The trait names are registered with these numbers in `0x00BEBD10`, whose only caller is `62967c: call 0xbebd10`; the strings at `0x00EA9A5C` and `0x00EA9A50` are "dragdeltax" and "dragdeltay":
  ```
  bec66d  push   0xfee
  bec672  push   0xea9a5c
  bec681  push   0xfef
  bec686  push   0xea9a50
  ```
- Open: nothing

### Map hook sites

- Kind: address
- Value: `0x0065FC21` (6 bytes, `8B 4E 70 8D 41 E4`, continue at `0x0065FC27`, or at `0x0065FE29` to skip the pan) and `0x0065FD00` (5 bytes, `C6 44 24 13 01`, continue at `0x0065FD05`)
- Status: verified
- Found: 2026-12-21, objdump, `pefile`, runtime log
- Evidence: confirmed in game on 2026-12-21: the log has `map hook, result: installed at 0x0065FD00`, `map hook, pan: installed at 0x0065FC21` and `map hook: first mouse move: mouse (1, 0), total (-1638, 0)`; the map moved, and both clicks and the gamepad worked. The code is quoted in "Map stick pan". No jump in `.text` lands inside either range, and no 4-byte value in the exe points inside one, so no jump table does either; `0x0065FC21` itself is the target of `65fc19: jne`.
  The function does `sub esp,0x10` and pushes `esi`, `ebp`, `edi` and `ebx`, so at both sites the arguments are at `[esp+0x24]` (code) and `[esp+0x28]`. `65fe29: pop ebx` followed by `65fe2a: mov ecx,[esp+0x20]` reads the same code. `esi` is the menu.
  The x87 stack is empty at the first site: the last use, `65fc10: fcomp`, pops the one value `65fbf9: fstp st(1)` left. `eax`, `ecx` and `edx` are not read before they are written. At the second site `ecx` is live (`this` of the next call).
  The return byte is what makes A work or not. The dispatcher calls the handler with -1 first and skips all buttons for that frame if it returns true (see "Menu gamepad dispatch"), so the second site keeps mouse movement from setting it
- Open: nothing

### MapMenu click handler

- Kind: signature
- Value: `0x00667730`, `void __thiscall MapMenu::HandleClick(int id, Tile* tile)`, slot `+0x0C` of the vtable `0x00E06F44`. Id `0x0C` with a null tile asks to set, move or remove the marker on either map, if `+0x74` is set
- Status: verified
- Found: 2026-12-21, objdump, `pefile`
- Evidence: the game makes the same call for the right mouse button in keyboard mode (`666f16`-`666f1c` skip this in gamepad mode):
  ```
  666fd8  push   0x1                        ; pressed this frame
  666fda  push   0x1                        ; right button
  666fe3  call   0xbe81c0
  666fe8  test   eax,eax
  666fea  je     0x66703d
  ...                                       ; and control 0xE not pressed (0xbe97a0)
  667006  mov    edx,DWORD PTR [esi]
  667008  mov    eax,DWORD PTR [edx+0xc]
  66700b  push   ebx                        ; 0
  66700c  push   0xc
  66700e  mov    ecx,esi
  667010  call   eax
  ```
  Id `0x0C` jumps by tab through `0x00668380`, whose first two entries, local and world, are both `0x00667CB1`. That takes the position from the middle of the map window in gamepad mode, and from the cursor otherwise, then shows a message box. Its callback `0x00663B00` sets or removes the marker:
  ```
  667cbc  call   0x477b00
  667cc1  test   al,al
  667cc3  je     0x667d40                   ; cursor position
  667cc5  mov    edi,DWORD PTR [ebx+0x28]   ; the clip window
  ```
  In the layout id 12 is `MM_ButtonX`, the X button. The function ends in `ret 0x8`
- Lead: `vendor/fose/src/fose/fose/GameMenus.h` (`HandleClick`)
- Open: nothing
