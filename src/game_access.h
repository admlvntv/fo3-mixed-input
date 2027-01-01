#pragma once

// Reads the game's memory and calls its functions, so the rest of the plugin does
// not have to deal with raw addresses. The addresses are in game.h.

#include "game.h"

#include <cstdint>

namespace game
{
template <typename T>
T ReadAt(std::uintptr_t address)
{
    return *reinterpret_cast<const T*>(address);
}

// Reads the field that is offset bytes into object.
template <typename T>
T ReadField(const void* object, std::uintptr_t offset)
{
    return ReadAt<T>(reinterpret_cast<std::uintptr_t>(object) + offset);
}

// Finds one of object's virtual functions. Such an object starts with a pointer
// to its vtable, the list of its virtual functions' addresses.
template <typename Function>
Function VirtualFunction(const void* object, std::uintptr_t vtableOffset)
{
    const auto vtable = ReadAt<std::uintptr_t>(reinterpret_cast<std::uintptr_t>(object));
    return reinterpret_cast<Function>(ReadAt<std::uintptr_t>(vtable + vtableOffset));
}

inline bool IsGamepadMode()
{
    return reinterpret_cast<IsGamepadModeFn>(kIsGamepadMode)();
}

// The game's input state, or null until the game has created it.
inline void* InputState()
{
    return ReadAt<void*>(kOSInputGlobalsPtr);
}

// This frame's mouse movement in counts. Right and down are positive.
struct MouseMovement
{
    std::int32_t x;
    std::int32_t y;

    bool IsZero() const { return x == 0 && y == 0; }
};

inline MouseMovement ReadMouseMovement(const void* input)
{
    return {ReadField<std::int32_t>(input, kMouseDeltaXOffset),
            ReadField<std::int32_t>(input, kMouseDeltaYOffset)};
}

// Whether the mouse button went down in this frame.
inline bool IsMouseButtonPressed(void* input, int button)
{
    return reinterpret_cast<GetMouseButtonFn>(kGetMouseButton)(input, button,
                                                               kMouseButtonPressed) != 0;
}

inline float MouseSensitivity()
{
    return ReadAt<float>(kMouseSensitivityValue);
}

// The direction the player looks in, in radians.
inline float ReadHeading(const void* player)
{
    return VirtualFunction<GetHeadingFn>(player, kGetHeadingVtableOffset)(player, 0);
}

inline bool IsSeated(const void* player)
{
    return VirtualFunction<GetSitStateFn>(player, kGetSitStateVtableOffset)(player) ==
           kSitStateSeated;
}

// The factor the game multiplies each camera turn by, worked out the way it does
// (notes/addresses.md, "Look turn scale"): the current field of view divided by
// the fDefaultWorldFOV setting, at most 1. Smaller when aiming down the sights.
inline float ZoomFactor()
{
    const auto* const sceneGraph = ReadAt<const void*>(kWorldSceneGraphPtr);
    if (sceneGraph == nullptr)
        return 1.0f;
    const auto worldFov = ReadAt<float>(kDefaultWorldFovValue);
    const auto currentFov = ReadField<float>(sceneGraph, kSceneGraphFovOffset);
    return worldFov > currentFov ? currentFov / worldFov : 1.0f;
}

inline std::int32_t OpenMapTab(const void* mapMenu)
{
    return ReadField<std::int32_t>(mapMenu, kMapTabOffset);
}

// Does what pressing A on the map does.
inline void PressMapA(void* mapMenu)
{
    reinterpret_cast<MapHandleInputFn>(kMapHandleInput)(mapMenu, kMapInputA, 1.0f);
}

// Does what the right mouse button does on the map in keyboard mode.
inline void ClickMapSetMarker(void* mapMenu)
{
    reinterpret_cast<MapHandleClickFn>(kMapHandleClick)(mapMenu, kMapClickSetMarker, nullptr);
}
}
