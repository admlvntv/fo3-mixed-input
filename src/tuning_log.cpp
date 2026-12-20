#include "tuning_log.h"

#include "game.h"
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

bool g_havePrevious = false;
DWORD g_previousTick = 0;
float g_previousHeading = 0.0f;
std::int32_t g_previousMouseX = 0;
bool g_previousStick = false;
float g_previousTurnScale = 1.0f;

double g_sumCounts = 0.0;
double g_sumTurn = 0.0;
float g_minTurnScale = 1.0f;
float g_maxTurnScale = 1.0f;
bool g_loggedStart = false;

float MouseSensitivity()
{
    return *reinterpret_cast<const float*>(game::kMouseSensitivityValue);
}

// f from "Look turn scale", computed the way the look code does.
float TurnScale()
{
    const auto object = *reinterpret_cast<const std::uint8_t* const*>(game::kTurnScaleObjectPtr);
    if (object == nullptr)
        return 1.0f;
    const float a = *reinterpret_cast<const float*>(game::kTurnScaleA);
    const float b = *reinterpret_cast<const float*>(object + game::kTurnScaleBOffset);
    return a > b ? b / a : 1.0f;
}

// Dots per 360 if the heading is in radians, or 0 if a factor is 0.
double ComputedDotsPer360(float sensitivity, float turnScale)
{
    const double perCount = static_cast<double>(g_scaleX) * sensitivity * turnScale;
    return perCount == 0.0 ? 0.0 : std::fabs(kTwoPi / perCount);
}

float ReadHeading(const void* lookThis)
{
    const auto vtable = *reinterpret_cast<const std::uintptr_t* const*>(lookThis);
    const auto getHeading = reinterpret_cast<game::GetHeadingFn>(
        vtable[game::kGetHeadingVtableOffset / sizeof(std::uintptr_t)]);
    return getHeading(lookThis, 0);
}

// turnScale is the zoom factor of the first frame the new measurement counts.
void StartOver(float turnScale)
{
    g_sumCounts = 0.0;
    g_sumTurn = 0.0;
    g_minTurnScale = g_maxTurnScale = turnScale;
}

void LogFullTurn()
{
    const double turns = std::fabs(g_sumTurn) / kTwoPi;
    const double measured = std::fabs(g_sumCounts) / turns;
    const float sensitivity = MouseSensitivity();
    const bool zoomChanged = g_maxTurnScale - g_minTurnScale > 0.001f * g_maxTurnScale;
    log_file::Write("tuning: full turn: measured %.1f dots per 360 (%.0f counts, %.1f degrees); "
                    "computed %.1f (fMouseSensitivity %g, fMouseScaleX %g, zoom factor %g)%s",
                    measured, g_sumCounts, g_sumTurn * 180.0 / kPi,
                    ComputedDotsPer360(sensitivity, g_previousTurnScale), sensitivity, g_scaleX,
                    g_previousTurnScale,
                    zoomChanged ? "; the zoom factor changed during this turn" : "");
}
}

void InitTuningLog(const Settings& settings)
{
    g_enabled = settings.tuningLog;
    g_scaleX = settings.mouseScaleX;
    if (g_enabled)
        log_file::Write("tuning: on; turn a full circle with the mouse alone, right stick still");
}

bool TuningLogEnabled()
{
    return g_enabled;
}

void TuningFrame(const void* lookThis, std::int32_t mouseX, std::int32_t stickX)
{
    const DWORD now = GetTickCount();
    const float heading = ReadHeading(lookThis);
    const float turnScale = TurnScale();

    if (!g_loggedStart)
    {
        g_loggedStart = true;
        const float sensitivity = MouseSensitivity();
        log_file::Write("tuning: first frame: heading %g, fMouseSensitivity %g, zoom factor %g, "
                        "computed %.1f dots per 360",
                        heading, sensitivity, turnScale,
                        ComputedDotsPer360(sensitivity, turnScale));
    }

    if (!g_havePrevious || now - g_previousTick > kMaxGapMs || g_previousStick)
    {
        StartOver(turnScale);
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
        if (g_previousTurnScale < g_minTurnScale)
            g_minTurnScale = g_previousTurnScale;
        if (g_previousTurnScale > g_maxTurnScale)
            g_maxTurnScale = g_previousTurnScale;

        if (std::fabs(g_sumTurn) >= kTwoPi)
        {
            LogFullTurn();
            StartOver(turnScale);
        }
    }

    g_havePrevious = true;
    g_previousTick = now;
    g_previousHeading = heading;
    g_previousMouseX = mouseX;
    g_previousStick = stickX != 0;
    g_previousTurnScale = turnScale;
}
