#pragma once

#include "settings.h"

// Patches the player look code so that, in gamepad mode, mouse movement is added
// to the right stick's look value. Patches nothing, and logs why, if the
// game's code is not what notes/addresses.md describes.
void InstallLookHook(const Settings& settings);
