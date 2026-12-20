#pragma once

#include "game.h"

#include <cstdint>

// The factor f the look code multiplies each turn by, read the way it computes
// it (notes/addresses.md, "Look turn scale"). 0.733333 unzoomed and smaller when
// aiming down the sights in the 2026-12-20 test.
inline float ZoomTurnScale()
{
    const auto object = *reinterpret_cast<const std::uint8_t* const*>(game::kTurnScaleObjectPtr);
    if (object == nullptr)
        return 1.0f;
    const float a = *reinterpret_cast<const float*>(game::kTurnScaleA);
    const float b = *reinterpret_cast<const float*>(object + game::kTurnScaleBOffset);
    return a > b ? b / a : 1.0f;
}
