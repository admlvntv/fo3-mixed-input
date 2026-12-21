#pragma once

#include "game.h"

#include <cstdint>

// The factor f the look code multiplies each turn by, worked out the way it does
// (notes/addresses.md, "Look turn scale"): the current field of view divided by
// the fDefaultWorldFOV setting, at most 1. Smaller when aiming down the sights.
inline float ZoomTurnScale()
{
    const auto sceneGraph = *reinterpret_cast<const std::uint8_t* const*>(game::kWorldSceneGraphPtr);
    if (sceneGraph == nullptr)
        return 1.0f;
    const float worldFov = *reinterpret_cast<const float*>(game::kDefaultWorldFovValue);
    const float currentFov = *reinterpret_cast<const float*>(sceneGraph + game::kSceneGraphFovOffset);
    return worldFov > currentFov ? currentFov / worldFov : 1.0f;
}
