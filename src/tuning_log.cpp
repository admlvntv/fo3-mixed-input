#include "tuning_log.h"

#include "game_access.h"
#include "log.h"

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

bool g_havePrevious = false;
DWORD g_previousTick = 0;
float g_previousHeading = 0.0f;
std::int32_t g_previousMouseX = 0;
bool g_previousStick = false;
float g_previousZoomFactor = 1.0f;

double g_sumCounts = 0.0;
double g_sumTurn = 0.0;
float g_minZoomFactor = 1.0f;
float g_maxZoomFactor = 1.0f;
bool g_loggedStart = false;

// Dots per 360 (the heading is in radians), or 0 if a factor is 0. With
// bMouseIgnoreZoom the look hook cancels the zoom factor for the mouse.
double ComputedDotsPer360(float sensitivity, float zoomFactor)
{
    const double zoom = g_ignoreZoom ? 1.0 : zoomFactor;
    const double perCount = static_cast<double>(g_scaleX) * sensitivity * zoom;
    return perCount == 0.0 ? 0.0 : std::fabs(kTwoPi / perCount);
}

// zoomFactor is the zoom factor of the first frame the new measurement counts.
void StartOver(float zoomFactor)
{
    g_sumCounts = 0.0;
    g_sumTurn = 0.0;
    g_minZoomFactor = g_maxZoomFactor = zoomFactor;
}

void LogFullTurn()
{
    const double turns = std::fabs(g_sumTurn) / kTwoPi;
    const double measured = std::fabs(g_sumCounts) / turns;
    const float sensitivity = game::MouseSensitivity();
    const bool zoomChanged = g_maxZoomFactor - g_minZoomFactor > 0.001f * g_maxZoomFactor;
    log_file::Write("tuning: full turn: measured %.1f dots per 360 (%.0f counts, %.1f degrees); "
                    "computed %.1f (fMouseSensitivity %g, fMouseScaleX %g, zoom factor %g)%s",
                    measured, g_sumCounts, g_sumTurn * 180.0 / kPi,
                    ComputedDotsPer360(sensitivity, g_previousZoomFactor), sensitivity, g_scaleX,
                    g_previousZoomFactor,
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

    if (!g_havePrevious || now - g_previousTick > kMaxGapMs || g_previousStick)
    {
        StartOver(zoomFactor);
    }
    else
    {
        double turn = static_cast<double>(heading) - g_previousHeading;
        if (turn > kPi)
            turn -= kTwoPi;
        else if (turn < -kPi)
            turn += kTwoPi;

        g_sumCounts += g_previousMouseX;
        g_sumTurn += turn;
        if (g_previousZoomFactor < g_minZoomFactor)
            g_minZoomFactor = g_previousZoomFactor;
        if (g_previousZoomFactor > g_maxZoomFactor)
            g_maxZoomFactor = g_previousZoomFactor;

        if (std::fabs(g_sumTurn) >= kTwoPi)
        {
            LogFullTurn();
            StartOver(zoomFactor);
        }
    }

    g_havePrevious = true;
    g_previousTick = now;
    g_previousHeading = heading;
    g_previousMouseX = mouseX;
    g_previousStick = stickX != 0;
    g_previousZoomFactor = zoomFactor;
}
