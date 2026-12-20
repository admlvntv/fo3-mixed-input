# Input-related sources in vendor/

Pointers for reverse engineering. Everything here is a lead, not evidence. Paths
are relative to `vendor/xnvse/nvse/nvse/` or `vendor/fose/src/fose/fose/`.

## xNVSE (New Vegas)

| File | Why it looks relevant |
| --- | --- |
| `GameOSDepend.h` | `OSInputGlobals`, the engine's input state. Names four control types: keyboard, mouse, joystick, gamepad. Most of the struct is unlabelled |
| `Hooks_DirectInput8Create.h`, `.cpp` | Wraps DirectInput devices. `DIHookControl::ProcessMouseData` edits `DIMOUSESTATE2` before the engine sees it |
| `Commands_Input.h`, `.cpp` | Reads and writes control binds, including gamepad; calls an engine function on `OSInputGlobals` |
| `Hooks_Gameplay.cpp` | Hooks calls to `OSInputGlobals::GetControlState` |
| `GameObjects.h` | `PlayerCharacter`, with `kControlFlag_Look`, `disabledControlFlags`, `bThirdPerson` |
| `GameUI.h` | `InterfaceManager` and menu types, for detecting open menus |
| `GameSettings.h` | `Setting` and setting collections, for sensitivity settings |
| `SafeWrite.h` | Helpers for patching code |

## FOSE (Fallout 3, so closer)

| File | Why it looks relevant |
| --- | --- |
| `GameOSDepend.h`, `.cpp` | `OSInputGlobals` for Fallout 3, and a global pointer for each runtime, including `FALLOUT_VERSION_1_7`. Its joystick parts are disabled with a comment that they were not checked |
| `Hooks_DirectInput8Create.h`, `.cpp` | FOSE replaces the game's `DirectInput8Create` import, so the game's DirectInput mouse already passes through FOSE code |
| `GameObjects.h` | `PlayerCharacter` for Fallout 3. Offsets differ from New Vegas |
| `GameInterface.h` | `InterfaceManager` for Fallout 3 |
| `GameRTTI_1_7_3.inl` | RTTI addresses for 1.7.0.3 |

Both the 1.7.0.4 and the 1.7.0.3 exe import `DINPUT8.dll` and `XINPUT1_3.dll`. For
1.7.0.3, the import slots, thunks and call sites are in `notes/addresses.md`, under
"Input imports and their callers".
