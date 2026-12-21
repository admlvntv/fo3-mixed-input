#include "patch.h"

#include "log.h"

#include <windows.h>

#include <cstdio>
#include <cstring>
#include <string>

bool CheckBytes(const char* name, std::uintptr_t site, const std::uint8_t* expected,
                std::size_t size)
{
    const auto* const bytes = reinterpret_cast<const std::uint8_t*>(site);
    if (std::memcmp(bytes, expected, size) == 0)
        return true;

    std::string found;
    for (std::size_t i = 0; i < size; ++i)
    {
        char text[4];
        std::snprintf(text, sizeof(text), " %02X", bytes[i]);
        found += text;
    }
    log_file::Write("%s: FAILED, unexpected bytes at 0x%08X:%s", name,
                    static_cast<unsigned>(site), found.c_str());
    return false;
}

bool WriteJump(const char* name, std::uintptr_t site, std::size_t size, void (*stub)())
{
    auto* const bytes = reinterpret_cast<std::uint8_t*>(site);
    DWORD oldProtect = 0;
    if (!VirtualProtect(bytes, size, PAGE_EXECUTE_READWRITE, &oldProtect))
    {
        log_file::Write("%s: FAILED, VirtualProtect error %lu", name, GetLastError());
        return false;
    }

    // A jmp rel32 is 5 bytes: the opcode 0xE9 and a 4-byte distance, counted from
    // the end of the jmp. nops fill the rest.
    constexpr std::size_t kJumpSize = 5;
    const auto target = reinterpret_cast<std::uintptr_t>(stub);
    const auto rel = static_cast<std::int32_t>(target - (site + kJumpSize));
    bytes[0] = 0xE9;  // jmp rel32
    std::memcpy(bytes + 1, &rel, sizeof(rel));
    std::memset(bytes + kJumpSize, 0x90, size - kJumpSize);  // nop

    VirtualProtect(bytes, size, oldProtect, &oldProtect);
    FlushInstructionCache(GetCurrentProcess(), bytes, size);

    log_file::Write("%s: installed at 0x%08X, stub at 0x%08X", name, static_cast<unsigned>(site),
                    static_cast<unsigned>(target));
    return true;
}
