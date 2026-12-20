#pragma once

// Addresses in Fallout3.exe 1.7.0.3. Each one has an entry with its evidence in
// notes/addresses.md, named in the comment next to it.

#include <cstdint>

namespace game
{
// "g_OSInputGlobals": OSInputGlobals*, null until the input system is created.
inline constexpr std::uintptr_t kOSInputGlobalsPtr = 0x011795C4;

// "OSInputGlobals mouse state": DIMOUSESTATE2 lX and lY in OSInputGlobals.
inline constexpr std::uintptr_t kMouseDeltaXOffset = 0x1B24;
inline constexpr std::uintptr_t kMouseDeltaYOffset = 0x1B28;

// "IsGamepadMode": bool __cdecl IsGamepadMode().
using IsGamepadModeFn = bool(__cdecl*)();
inline constexpr std::uintptr_t kIsGamepadMode = 0x00477B00;

// "Look hook site": cmp BYTE PTR ds:0x107bcd0,0x0, then je at kLookHookReturn.
inline constexpr std::uintptr_t kLookHookSite = 0x0077C276;
inline constexpr std::uintptr_t kLookHookReturn = 0x0077C27D;
inline constexpr std::uint8_t kLookHookOriginal[] = {0x80, 0x3D, 0xD0, 0xBC, 0x07, 0x01, 0x00};

// "Look input source switch": the bInvertYValues value byte the hooked cmp reads.
inline constexpr std::uintptr_t kInvertYValue = 0x0107BCD0;
}
