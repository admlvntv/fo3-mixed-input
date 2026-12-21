#pragma once

#include <windows.h>

struct Settings
{
    // A mouse count is one unit of movement as the mouse reports it.
    // Mouse counts are multiplied by these before they are added to the right
    // stick's look value. The game's fMouseSensitivity applies after that.
    float mouseScaleX = 1.0f;
    float mouseScaleY = 1.0f;

    // Undoes the game's zoom slowdown for mouse counts, so one mouse count turns
    // the camera the same amount whether aiming down the sights or not.
    bool mouseIgnoreZoom = true;

    // Lets the mouse move the Pip-Boy map, fast travel (left click) and set the
    // marker (right click) in gamepad mode.
    bool mapMouse = false;

    // How far the view moves over the map per mouse count. Negative: drags the
    // map instead.
    float mapMouseScale = 1.0f;

    // Writes the dots per 360 the camera turns at, worked out and measured, to
    // the log. For tuning Steam Input.
    bool tuningLog = false;
};

// Reads <plugin name>.ini next to the plugin DLL. Missing keys keep their
// defaults.
Settings LoadSettings(HMODULE plugin);
