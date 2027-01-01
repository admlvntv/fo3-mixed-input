#pragma once

// Addresses in Fallout3.exe 1.7.0.3. Each one has an entry with its evidence in
// notes/addresses.md, named in the comment next to it.
//
// "Look code" is the game code that turns the player's camera from the stick or
// the mouse. It is part of a larger function the notes call the look handler.
//
// A name ending in Offset is a distance in bytes from the start of an object, or of
// its vtable. One ending in Fn is the type of a game function.

#include <cstdint>

namespace game
{
// ---- Input ----

// "g_OSInputGlobals": OSInputGlobals*, null until the input system is created.
inline constexpr std::uintptr_t kOSInputGlobalsPtr = 0x011795C4;

// "OSInputGlobals mouse state": DIMOUSESTATE2 lX and lY in OSInputGlobals.
inline constexpr std::uintptr_t kMouseDeltaXOffset = 0x1B24;
inline constexpr std::uintptr_t kMouseDeltaYOffset = 0x1B28;

// "Mouse button getter": int __thiscall GetMouseButton(this, int button, int query).
using GetMouseButtonFn = int(__thiscall*)(void* self, int button, int query);
inline constexpr std::uintptr_t kGetMouseButton = 0x00BE81C0;
inline constexpr int kMouseButtonLeft = 0;
inline constexpr int kMouseButtonRight = 1;
inline constexpr int kMouseButtonPressed = 1;

// "IsGamepadMode": bool __cdecl IsGamepadMode().
using IsGamepadModeFn = bool(__cdecl*)();
inline constexpr std::uintptr_t kIsGamepadMode = 0x00477B00;

// ---- Camera ----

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

// ---- Pip-Boy map ----

// "MapMenu fields": the open tab.
inline constexpr std::uintptr_t kMapTabOffset = 0x70;
inline constexpr std::int32_t kMapTabLocal = 0x1C;
inline constexpr std::int32_t kMapTabWorld = 0x1D;

// "MapMenu input handler": bool __thiscall HandleInput(this, int code, float).
using MapHandleInputFn = bool(__thiscall*)(void* self, int code, float);
inline constexpr std::uintptr_t kMapHandleInput = 0x0065FAB0;
inline constexpr int kMapInputFrame = -1;
inline constexpr int kMapInputA = 9;

// "MapMenu click handler": void __thiscall HandleClick(this, int id, Tile*).
using MapHandleClickFn = void(__thiscall*)(void* self, int id, void* tile);
inline constexpr std::uintptr_t kMapHandleClick = 0x00667730;
inline constexpr int kMapClickSetMarker = 0x0C;

// "Map stick pan": the game multiplies the stick by 20 and divides it by 32767 to
// get how far the map moves.
inline constexpr float kMapStickUnitsPerPixel = 32767.0f / 20.0f;

// ---- Patched places ----
//
// Each hook overwrites the game's code at its Site. Original is the code that is
// there, which the plugin checks for first, and Return is where the game goes on
// afterwards: the first instruction that was not overwritten.

// "Look hook site": cmp BYTE PTR ds:0x107bcd0,0x0, then a je at kLookHookReturn.
inline constexpr std::uintptr_t kLookHookSite = 0x0077C276;
inline constexpr std::uint8_t kLookHookOriginal[] = {0x80, 0x3D, 0xD0, 0xBC, 0x07, 0x01, 0x00};
inline constexpr std::uintptr_t kLookHookReturn = kLookHookSite + sizeof(kLookHookOriginal);

// "Look input source switch": the bInvertYValues value byte the hooked cmp reads.
inline constexpr std::uintptr_t kInvertYValue = 0x0107BCD0;

// "Map hook sites", the pan hook: mov ecx,[esi+0x70]; lea eax,[ecx-0x1c].
inline constexpr std::uintptr_t kMapPanHookSite = 0x0065FC21;
inline constexpr std::uint8_t kMapPanHookOriginal[] = {0x8B, 0x4E, 0x70, 0x8D, 0x41, 0xE4};
inline constexpr std::uintptr_t kMapPanHookReturn = kMapPanHookSite + sizeof(kMapPanHookOriginal);
// Where to go on instead, to leave out the game's own pan.
inline constexpr std::uintptr_t kMapPanSkip = 0x0065FE29;

// "Map hook sites", the result hook: mov BYTE PTR [esp+0x13],0x1.
inline constexpr std::uintptr_t kMapResultHookSite = 0x0065FD00;
inline constexpr std::uint8_t kMapResultHookOriginal[] = {0xC6, 0x44, 0x24, 0x13, 0x01};
inline constexpr std::uintptr_t kMapResultHookReturn =
    kMapResultHookSite + sizeof(kMapResultHookOriginal);

// The addresses worked out above, as notes/addresses.md gives them.
static_assert(kLookHookReturn == 0x0077C27D);
static_assert(kMapPanHookReturn == 0x0065FC27);
static_assert(kMapResultHookReturn == 0x0065FD05);
}
