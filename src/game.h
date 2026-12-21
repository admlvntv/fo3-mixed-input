#pragma once

// Addresses in Fallout3.exe 1.7.0.3. Each one has an entry with its evidence in
// notes/addresses.md, named in the comment next to it.
//
// "Look code" is the game code that turns the player's camera from the stick or
// the mouse. It is part of a larger function the notes call the look handler.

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

// "Look rotation apply": the fMouseSensitivity value (float) the look code
// multiplies X and Y by.
inline constexpr std::uintptr_t kMouseSensitivityValue = 0x0107BCE0;

// "Look turn scale": the turn is also multiplied by f = current / world when the
// current field of view (FOV) is below the world setting, else by 1. The current
// one is the FOV last set on the world scene graph. In first person that is the
// arms and weapon's, so f is below 1 even unzoomed with the usual settings.
//
// "Field of view settings": the fDefaultWorldFOV value (float, degrees).
inline constexpr std::uintptr_t kDefaultWorldFovValue = 0x0116DA00;
// "SceneGraph current field of view": SceneGraph*, and its current FOV (float,
// degrees).
inline constexpr std::uintptr_t kWorldSceneGraphPtr = 0x0107A224;
inline constexpr std::uintptr_t kSceneGraphFovOffset = 0xBC;

// "Look heading read": float __thiscall GetHeading(this, int), vtable slot of
// the look handler's this (ebp at kLookHookSite). The look code passes 0.
using GetHeadingFn = float(__thiscall*)(const void* self, std::int32_t);
inline constexpr std::uintptr_t kGetHeadingVtableOffset = 0x2BC;

// "Seated heading": int __thiscall GetSitState(this), vtable slot of the same
// object. In state 4, seated, the game does not multiply X by the zoom factor.
using GetSitStateFn = int(__thiscall*)(const void* self);
inline constexpr std::uintptr_t kGetSitStateVtableOffset = 0x214;
inline constexpr int kSitStateSeated = 4;
}
