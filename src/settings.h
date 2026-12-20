#pragma once

#include <windows.h>

struct Settings
{
    // Mouse counts are multiplied by these before they are added to the right
    // stick's look value. The game's fMouseSensitivity applies after that.
    float mouseScaleX = 1.0f;
    float mouseScaleY = 1.0f;

    // Writes the dots per 360 the camera turns at, worked out and measured, to
    // the log. For tuning Steam Input.
    bool tuningLog = false;
};

// Reads <plugin name>.ini next to the plugin DLL. Missing keys keep their
// defaults.
Settings LoadSettings(HMODULE plugin);
