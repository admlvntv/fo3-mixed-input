#include "log.h"

#include "plugin_path.h"

#include <cstdarg>
#include <cstdio>
#include <string>

namespace
{
HANDLE g_file = INVALID_HANDLE_VALUE;
}

void log_file::Open(HMODULE plugin)
{
    if (g_file != INVALID_HANDLE_VALUE)
        return;

    const std::wstring path = PluginFilePath(plugin, L".log");
    if (path.empty())
        return;

    g_file = CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS,
                         FILE_ATTRIBUTE_NORMAL, nullptr);
}

void log_file::Write(const char* format, ...)
{
    if (g_file == INVALID_HANDLE_VALUE)
        return;

    char line[1024];
    va_list args;
    va_start(args, format);
    std::vsnprintf(line, sizeof(line), format, args);
    va_end(args);

    const std::string text = std::string(line) + "\r\n";
    DWORD written = 0;
    WriteFile(g_file, text.data(), static_cast<DWORD>(text.size()), &written, nullptr);
}
