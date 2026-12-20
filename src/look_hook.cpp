#include "look_hook.h"

#include "game.h"
#include "log.h"
#include "tuning_log.h"
#include "zoom.h"

#include <cstdint>
#include <cstring>

// The hook replaces the 7-byte cmp at game::kLookHookSite with a jmp to
// LookHookStub and two nops. That cmp is the first instruction the stick and
// mouse paths of the look code share (notes/addresses.md, "Look hook site").
// There X is in edi and [esp+0x18], Y in esi and [esp+0x14]; the game reads
// both copies later. The stub lets AddMouseToLook change the stack copies,
// reloads the registers from them, replays the cmp and jumps back to the je
// after it. It also passes ebp, the look handler's this, for the tuning log
// (notes/addresses.md, "Look heading read").

namespace
{
float g_scaleX = 1.0f;
float g_scaleY = 1.0f;
bool g_ignoreZoom = true;

// Below this the zoom factor is taken as broken and the mouse is not
// compensated, rather than turned by a huge amount.
constexpr float kMinZoomTurnScale = 0.01f;

// Fractions of a count left over by the scale factors, carried to the next
// frame so slow movement is not lost to rounding.
float g_restX = 0.0f;
float g_restY = 0.0f;

bool g_loggedFirstAdd = false;

std::uintptr_t g_lookReturn = game::kLookHookReturn;

void __cdecl AddMouseToLook(std::int32_t* x, std::int32_t* y, const void* lookThis)
{
    // Outside gamepad mode the game already reads the mouse here.
    if (!reinterpret_cast<game::IsGamepadModeFn>(game::kIsGamepadMode)())
        return;

    const auto input = *reinterpret_cast<const std::uint8_t* const*>(game::kOSInputGlobalsPtr);
    if (input == nullptr)
        return;

    const auto mouseX = *reinterpret_cast<const std::int32_t*>(input + game::kMouseDeltaXOffset);
    const auto mouseY = *reinterpret_cast<const std::int32_t*>(input + game::kMouseDeltaYOffset);
    if (TuningLogEnabled())
        TuningFrame(lookThis, mouseX, *x);
    if (mouseX == 0 && mouseY == 0)
        return;

    // The game multiplies the whole look value by the zoom factor after this
    // hook; dividing the mouse part by it first cancels that for the mouse.
    float zoom = 1.0f;
    if (g_ignoreZoom)
    {
        const float turnScale = ZoomTurnScale();
        if (turnScale >= kMinZoomTurnScale)
            zoom = 1.0f / turnScale;
    }

    g_restX += static_cast<float>(mouseX) * g_scaleX * zoom;
    g_restY += static_cast<float>(mouseY) * g_scaleY * zoom;
    const auto addX = static_cast<std::int32_t>(g_restX);  // truncates toward zero
    const auto addY = static_cast<std::int32_t>(g_restY);
    g_restX -= static_cast<float>(addX);
    g_restY -= static_cast<float>(addY);

    if (!g_loggedFirstAdd)
    {
        g_loggedFirstAdd = true;
        log_file::Write("look hook: first mouse add: mouse (%d, %d), stick (%d, %d), added (%d, %d)",
                        mouseX, mouseY, *x, *y, addX, addY);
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

__declspec(naked) void LookHookStub()
{
    __asm {
        pushad                              // 0x20 bytes
        push    ebp                         // lookThis
        lea     eax, [esp + 0x04 + 0x20 + 0x14]  // &Y
        push    eax
        lea     eax, [esp + 0x08 + 0x20 + 0x18]  // &X
        push    eax
        call    AddMouseToLook
        add     esp, 12
        popad
        mov     edi, [esp + 0x18]
        mov     esi, [esp + 0x14]
        cmp     byte ptr ds:[0x0107BCD0], 0  // the replaced instruction
        jmp     dword ptr [g_lookReturn]
    }
}
}

bool InstallLookHook(const Settings& settings)
{
    g_scaleX = settings.mouseScaleX;
    g_scaleY = settings.mouseScaleY;
    g_ignoreZoom = settings.mouseIgnoreZoom;

    auto* const site = reinterpret_cast<std::uint8_t*>(game::kLookHookSite);
    constexpr std::size_t kSize = sizeof(game::kLookHookOriginal);
    if (std::memcmp(site, game::kLookHookOriginal, kSize) != 0)
    {
        log_file::Write("look hook: FAILED, unexpected bytes at 0x%08X: %02X %02X %02X %02X %02X %02X %02X",
                        game::kLookHookSite, site[0], site[1], site[2], site[3], site[4], site[5],
                        site[6]);
        return false;
    }

    DWORD oldProtect = 0;
    if (!VirtualProtect(site, kSize, PAGE_EXECUTE_READWRITE, &oldProtect))
    {
        log_file::Write("look hook: FAILED, VirtualProtect error %lu", GetLastError());
        return false;
    }

    const auto stub = reinterpret_cast<std::uintptr_t>(&LookHookStub);
    const auto rel = static_cast<std::int32_t>(stub - (game::kLookHookSite + 5));
    site[0] = 0xE9;  // jmp rel32
    std::memcpy(site + 1, &rel, sizeof(rel));
    site[5] = 0x90;
    site[6] = 0x90;

    VirtualProtect(site, kSize, oldProtect, &oldProtect);
    FlushInstructionCache(GetCurrentProcess(), site, kSize);

    log_file::Write("look hook: installed at 0x%08X, stub at 0x%08X", game::kLookHookSite,
                    static_cast<unsigned>(stub));
    return true;
}
