#include "tuning_log.h"

#include "game_access.h"
#include "log.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <windows.h>

// Each frame the hook reads the heading through the game's own getter. The turn
// a frame applies happens after the hook, so the heading read in this frame
// minus the one read in the frame before is the previous frame's turn, and is
// paired with the previous frame's mouse counts. Over a full circle the summed
// counts are the measured dots per 360. A frame where the stick also turned, or
// a gap of more than kMaxGapMs (a menu, keyboard mode, a load), starts over.

namespace
{
constexpr double kPi = 3.14159265358979323846;
constexpr double kTwoPi = 2.0 * kPi;
constexpr DWORD kMaxGapMs = 250;

bool g_enabled = false;
float g_scaleX = 1.0f;
bool g_ignoreZoom = true;

// What the frame before this one looked like.
struct PreviousFrame
{
    bool valid = false;  // false until there has been one
    DWORD tick = 0;
    float heading = 0.0f;
    std::int32_t mouseX = 0;
    bool stickMoved = false;
    float zoomFactor = 1.0f;
};
PreviousFrame g_previous;

// The turn being measured, added up since it started.
struct TurnMeasurement
{
    double counts = 0.0;
    double angle = 0.0;  // radians
    float minZoomFactor = 1.0f;
    float maxZoomFactor = 1.0f;
};
TurnMeasurement g_turn;

bool g_loggedStart = false;

// Dots per 360 (the heading is in radians), or 0 if a factor is 0. With
// bMouseIgnoreZoom the look hook cancels the zoom factor for the mouse.
double ComputedDotsPer360(float sensitivity, float zoomFactor)
{
    const double zoom = g_ignoreZoom ? 1.0 : zoomFactor;
    const double perCount = static_cast<double>(g_scaleX) * sensitivity * zoom;
    return perCount == 0.0 ? 0.0 : std::fabs(kTwoPi / perCount);
}

// zoomFactor is that of the first frame the new measurement counts.
void StartOver(float zoomFactor)
{
    g_turn = {};
    g_turn.minZoomFactor = zoomFactor;
    g_turn.maxZoomFactor = zoomFactor;
}

// The angle from one heading to another, the short way round. Headings jump
// between 0 and a full circle, which would otherwise look like a huge turn.
double AngleBetween(float from, float to)
{
    const double angle = static_cast<double>(to) - from;
    if (angle > kPi)
        return angle - kTwoPi;
    if (angle < -kPi)
        return angle + kTwoPi;
    return angle;
}

void LogFullTurn()
{
    const double turns = std::fabs(g_turn.angle) / kTwoPi;
    const double measured = std::fabs(g_turn.counts) / turns;
    const float sensitivity = game::MouseSensitivity();
    const bool zoomChanged =
        g_turn.maxZoomFactor - g_turn.minZoomFactor > 0.001f * g_turn.maxZoomFactor;
    log_file::Write("tuning: full turn: measured %.1f dots per 360 (%.0f counts, %.1f degrees); "
                    "computed %.1f (fMouseSensitivity %g, fMouseScaleX %g, zoom factor %g)%s",
                    measured, g_turn.counts, g_turn.angle * 180.0 / kPi,
                    ComputedDotsPer360(sensitivity, g_previous.zoomFactor), sensitivity, g_scaleX,
                    g_previous.zoomFactor,
                    zoomChanged ? "; the zoom factor changed during this turn" : "");
}
}

void InitTuningLog(const Settings& settings)
{
    g_enabled = settings.tuningLog;
    g_scaleX = settings.mouseScaleX;
    g_ignoreZoom = settings.mouseIgnoreZoom;
    if (g_enabled)
        log_file::Write("tuning: on; turn a full circle with the mouse alone, right stick still");
}

bool TuningLogEnabled()
{
    return g_enabled;
}

void TuningFrame(const void* player, std::int32_t mouseX, std::int32_t stickX)
{
    const DWORD now = GetTickCount();
    const float heading = game::ReadHeading(player);
    const float zoomFactor = game::ZoomFactor();

    if (!g_loggedStart)
    {
        g_loggedStart = true;
        const float sensitivity = game::MouseSensitivity();
        log_file::Write("tuning: first frame: heading %g, fMouseSensitivity %g, zoom factor %g, "
                        "computed %.1f dots per 360",
                        heading, sensitivity, zoomFactor,
                        ComputedDotsPer360(sensitivity, zoomFactor));
    }

    if (!g_previous.valid || now - g_previous.tick > kMaxGapMs || g_previous.stickMoved)
    {
        StartOver(zoomFactor);
    }
    else
    {
        g_turn.counts += g_previous.mouseX;
        g_turn.angle += AngleBetween(g_previous.heading, heading);
        g_turn.minZoomFactor = std::min(g_turn.minZoomFactor, g_previous.zoomFactor);
        g_turn.maxZoomFactor = std::max(g_turn.maxZoomFactor, g_previous.zoomFactor);

        if (std::fabs(g_turn.angle) >= kTwoPi)
        {
            LogFullTurn();
            StartOver(zoomFactor);
        }
    }

    g_previous = {true, now, heading, mouseX, stickX != 0, zoomFactor};
}
