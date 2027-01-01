#include "map_hook.h"

#include "game_access.h"
#include "log.h"
#include "patch.h"

#include <algorithm>
#include <cstdint>

// Two hooks in the map menu's input handler (notes/addresses.md, "Map hook
// sites"), in the part that moves the map with the right stick:
//
// - The pan hook runs after the stick's dead zone. It adds the mouse to the
//   stick's X and Y, and turns mouse clicks into the matching map action.
// - The result hook replaces "return true" after the map has moved. The game
//   ignores all buttons in a frame where the handler returns true. A gyro moves
//   the mouse all the time, so A would hardly ever work; only the stick may
//   cause a true.

namespace
{
constexpr char kPanName[] = "map hook, pan";
constexpr char kResultName[] = "map hook, result";

float g_scale = 1.0f;

// Set by the once-a-frame call, for the second call in the same frame.
bool g_mouseMoved = false;

// Whether the stick itself moved the map. Starts true, the game's own behavior.
bool g_stickMoved = true;

bool g_loggedFirstMove = false;

std::uintptr_t g_panReturn = game::kMapPanHookReturn;
std::uintptr_t g_panSkip = game::kMapPanSkip;
std::uintptr_t g_resultReturn = game::kMapResultHookReturn;

std::int32_t AddCounts(std::int32_t stick, float counts)
{
    // Far above any real movement; keeps a wild scale from overflowing.
    constexpr float kMax = 1.0e9f;
    const float units = counts * g_scale * game::kMapStickUnitsPerPixel;
    return stick + static_cast<std::int32_t>(std::clamp(units, -kMax, kMax));
}

// Turns a mouse click into the matching map action. Returns whether there was one:
// both open a message box, so nothing else should happen in that frame.
bool HandleClick(void* menu, void* input)
{
    if (game::IsMouseButtonPressed(input, game::kMouseButtonLeft))
    {
        log_file::Write("map hook: left click");
        game::PressMapA(menu);
        return true;
    }
    if (game::IsMouseButtonPressed(input, game::kMouseButtonRight))
    {
        log_file::Write("map hook: right click");
        game::ClickMapSetMarker(menu);
        return true;
    }
    return false;
}

// What OnMapPan tells PanHookStub to do next: carry on with the game's own code
// that moves the map, or jump past it.
constexpr int kRunGamePan = 0;
constexpr int kSkipGamePan = 1;

// Called by PanHookStub. x and y are the right stick after the dead zone.
int __cdecl OnMapPan(void* menu, std::int32_t* x, std::int32_t* y, int code)
{
    // The game calls the handler once a frame with kMapInputFrame, then again
    // with the pressed button, or 0. The mouse belongs to the first call only.
    // After a mouse move the second one has a still stick, and would end the
    // move at once.
    if (code != game::kMapInputFrame)
        return g_mouseMoved ? kSkipGamePan : kRunGamePan;

    g_mouseMoved = false;
    g_stickMoved = *x != 0 || *y != 0;

    const std::int32_t tab = game::OpenMapTab(menu);
    if (tab != game::kMapTabLocal && tab != game::kMapTabWorld)
        return kRunGamePan;

    void* const input = game::InputState();
    if (input == nullptr)
        return kRunGamePan;

    if (HandleClick(menu, input))
        return kSkipGamePan;

    const game::MouseMovement mouse = game::ReadMouseMovement(input);
    if (mouse.IsZero())
        return kRunGamePan;

    // The view follows the mouse, as it does the stick. Stick Y is positive
    // upward and mouse Y downward, so Y changes sign.
    g_mouseMoved = true;
    *x = AddCounts(*x, static_cast<float>(mouse.x));
    *y = AddCounts(*y, -static_cast<float>(mouse.y));

    if (!g_loggedFirstMove)
    {
        g_loggedFirstMove = true;
        log_file::Write("map hook: first mouse move: mouse (%d, %d), total (%d, %d)", mouse.x,
                        mouse.y, *x, *y);
    }
    return kRunGamePan;
}

// naked, and the [esp + ...] offsets count what the stub itself has pushed: see
// LookHookStub in look_hook.cpp. pushad is 0x20 bytes, each push 4.
//
// At the site the menu is in esi, X in ebx and [esp+0x18], Y in edi and
// [esp+0x14], and the handler's code argument at [esp+0x24].
__declspec(naked) void PanHookStub()
{
    __asm {
        pushad                              // 0x20 bytes
        push    dword ptr [esp + 0x20 + 0x24]    // code
        lea     eax, [esp + 0x04 + 0x20 + 0x14]  // &Y
        push    eax
        lea     eax, [esp + 0x08 + 0x20 + 0x18]  // &X
        push    eax
        push    esi                         // menu
        call    OnMapPan
        add     esp, 16                     // drop the 4 arguments (__cdecl)
        test    eax, eax                    // kRunGamePan or kSkipGamePan
        popad                               // leaves the flags alone
        jnz     skip
        mov     ebx, [esp + 0x18]           // X, with the mouse added
        mov     edi, [esp + 0x14]           // Y, with the mouse added
        // The two replaced instructions.
        mov     ecx, [esi + 0x70]
        lea     eax, [ecx - 0x1C]
        jmp     dword ptr [g_panReturn]
    skip:
        jmp     dword ptr [g_panSkip]
    }
}

// Replaces mov byte ptr [esp+0x13], 1, which sets the handler's return value.
// ecx is in use here, so only eax is borrowed.
__declspec(naked) void ResultHookStub()
{
    __asm {
        push    eax
        mov     al, [g_stickMoved]
        or      byte ptr [esp + 0x04 + 0x13], al
        pop     eax
        jmp     dword ptr [g_resultReturn]
    }
}
}

bool InstallMapHook(const Settings& settings)
{
    if (!settings.mapMouse)
    {
        log_file::Write("map hook: off (bMapMouse=0)");
        return true;
    }
    g_scale = settings.mapMouseScale;

    // Check both places before changing either. The result hook goes first: on its
    // own it does what the game does.
    constexpr std::size_t kPanSize = sizeof(game::kMapPanHookOriginal);
    constexpr std::size_t kResultSize = sizeof(game::kMapResultHookOriginal);
    return CheckBytes(kPanName, game::kMapPanHookSite, game::kMapPanHookOriginal, kPanSize) &&
           CheckBytes(kResultName, game::kMapResultHookSite, game::kMapResultHookOriginal,
                      kResultSize) &&
           WriteJump(kResultName, game::kMapResultHookSite, kResultSize, &ResultHookStub) &&
           WriteJump(kPanName, game::kMapPanHookSite, kPanSize, &PanHookStub);
}
