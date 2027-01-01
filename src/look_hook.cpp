#include "look_hook.h"

#include "game_access.h"
#include "log.h"
#include "patch.h"
#include "tuning_log.h"

#include <cstdint>

// The hook replaces the 7-byte cmp at game::kLookHookSite with a jmp to
// LookHookStub and two nops. That cmp is the first instruction the stick and
// mouse paths of the look code share (notes/addresses.md, "Look hook site").
// There X is in edi and [esp+0x18], Y in esi and [esp+0x14]; the game reads
// both copies later. The stub lets AddMouseToLook change the stack copies,
// reloads the registers from them, replays the cmp and jumps back to the je
// after it. It also passes ebp, which holds the player object, for the seated
// check and the tuning log (notes/addresses.md, "Look heading read").
//
// The stub saves the general registers but not the floating-point ones: at the
// site the game has no value of its own in them that it reads later
// (notes/addresses.md, "Look hook floating-point state").

namespace
{
constexpr char kName[] = "look hook";

float g_scaleX = 1.0f;
float g_scaleY = 1.0f;
bool g_ignoreZoom = true;

// Below this the zoom factor is taken as broken and the mouse is not
// compensated, rather than turned by a huge amount.
constexpr float kMinZoomFactor = 0.01f;

// Fractions of a count left over by the scale factors, carried to the next
// frame so slow movement is not lost to rounding.
float g_leftoverX = 0.0f;
float g_leftoverY = 0.0f;

bool g_loggedFirstAdd = false;

std::uintptr_t g_lookReturn = game::kLookHookReturn;

// What to multiply the mouse movement by to cancel the game's zoom slowdown.
struct ZoomCorrection
{
    float x = 1.0f;
    float y = 1.0f;
};

// The game multiplies the whole look value by the zoom factor after this hook;
// dividing the mouse part by it first cancels that for the mouse. Seated, the
// game leaves the factor out for X, so there is nothing to cancel
// (notes/addresses.md, "Seated heading").
ZoomCorrection GetZoomCorrection(const void* player)
{
    ZoomCorrection correction;
    if (!g_ignoreZoom)
        return correction;

    const float zoomFactor = game::ZoomFactor();
    if (zoomFactor < kMinZoomFactor)
        return correction;

    correction.y = 1.0f / zoomFactor;
    if (!game::IsSeated(player))
        correction.x = correction.y;
    return correction;
}

// Adds counts to leftover, then takes the whole part out and returns it.
std::int32_t TakeWholeCounts(float& leftover, float counts)
{
    leftover += counts;
    const auto whole = static_cast<std::int32_t>(leftover);  // truncates toward zero
    leftover -= static_cast<float>(whole);
    return whole;
}

// Called by LookHookStub each time the look code runs. x and y are the look value
// the game is about to turn the camera by.
void __cdecl AddMouseToLook(std::int32_t* x, std::int32_t* y, const void* player)
{
    // Outside gamepad mode the game already reads the mouse here.
    if (!game::IsGamepadMode())
        return;

    const void* const input = game::InputState();
    if (input == nullptr)
        return;

    const game::MouseMovement mouse = game::ReadMouseMovement(input);
    if (TuningLogEnabled())
        TuningFrame(player, mouse.x, *x);
    if (mouse.IsZero())
        return;

    const ZoomCorrection correction = GetZoomCorrection(player);
    const std::int32_t addX =
        TakeWholeCounts(g_leftoverX, static_cast<float>(mouse.x) * g_scaleX * correction.x);
    const std::int32_t addY =
        TakeWholeCounts(g_leftoverY, static_cast<float>(mouse.y) * g_scaleY * correction.y);

    if (!g_loggedFirstAdd)
    {
        g_loggedFirstAdd = true;
        log_file::Write("look hook: first mouse add: mouse (%d, %d), stick (%d, %d), added (%d, %d)",
                        mouse.x, mouse.y, *x, *y, addX, addY);
    }

    *x += addX;
    *y += addY;
}

// The bInvertYValues address in the replayed cmp below is a literal; check it
// against the original bytes it replaces.
static_assert(game::kLookHookOriginal[0] == 0x80 && game::kLookHookOriginal[1] == 0x3D &&
              game::kLookHookOriginal[6] == 0x00);
static_assert((game::kLookHookOriginal[2] | game::kLookHookOriginal[3] << 8 |
               game::kLookHookOriginal[4] << 16 |
               static_cast<std::uint32_t>(game::kLookHookOriginal[5]) << 24) ==
              game::kInvertYValue);
static_assert(game::kInvertYValue == 0x0107BCD0);

// naked: the compiler adds no code of its own, which would move esp and change
// registers before the stub has saved them.
//
// The [esp + ...] offsets below add up what the stub itself has pushed so far
// and the game's own stack slot. pushad pushes 8 registers, 0x20 bytes; each
// push after it adds 4. So &Y is 0x04 (ebp) + 0x20 (pushad) + 0x14 (the slot).
__declspec(naked) void LookHookStub()
{
    __asm {
        pushad                              // 0x20 bytes
        push    ebp                         // player
        lea     eax, [esp + 0x04 + 0x20 + 0x14]  // &Y
        push    eax
        lea     eax, [esp + 0x08 + 0x20 + 0x18]  // &X
        push    eax
        call    AddMouseToLook
        add     esp, 12                     // drop the 3 arguments (__cdecl)
        popad
        mov     edi, [esp + 0x18]           // X, with the mouse added
        mov     esi, [esp + 0x14]           // Y, with the mouse added
        // The replaced instruction. It comes last because the game's je at
        // kLookHookReturn tests the flags it sets; jmp leaves them alone.
        cmp     byte ptr ds:[0x0107BCD0], 0
        // Through a variable, because inline asm cannot jump straight to a
        // numeric address.
        jmp     dword ptr [g_lookReturn]
    }
}
}

bool InstallLookHook(const Settings& settings)
{
    g_scaleX = settings.mouseScaleX;
    g_scaleY = settings.mouseScaleY;
    g_ignoreZoom = settings.mouseIgnoreZoom;

    constexpr std::size_t kSize = sizeof(game::kLookHookOriginal);
    return CheckBytes(kName, game::kLookHookSite, game::kLookHookOriginal, kSize) &&
           WriteJump(kName, game::kLookHookSite, kSize, &LookHookStub);
}
