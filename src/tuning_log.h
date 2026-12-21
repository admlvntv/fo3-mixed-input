#pragma once

#include "settings.h"

#include <cstdint>

// The tuning log (bTuningLog): dots per 360, worked out from the settings and
// measured from the player's heading. Dots per 360 is how many mouse counts turn
// the camera one full circle; Steam Input calls it "Pixels Per 360".
void InitTuningLog(const Settings& settings);

bool TuningLogEnabled();

// Called by the look hook once a frame in gamepad mode, before the mouse is
// added. lookThis is the look handler's this; mouseX the raw mouse counts and
// stickX the right stick's look value for this frame.
void TuningFrame(const void* lookThis, std::int32_t mouseX, std::int32_t stickX);
