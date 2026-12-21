#pragma once

#include "settings.h"

// Lets the mouse move the Pip-Boy map, fast travel and set the marker in gamepad
// mode, on top of the gamepad. Does nothing when settings.mapMouse is off.
// Returns false, and logs why, if the game's code is not what the plugin expects.
bool InstallMapHook(const Settings& settings);
