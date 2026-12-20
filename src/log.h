#pragma once

#include <windows.h>

namespace log_file
{
// Creates (or truncates) <plugin name>.log in the same folder as the plugin DLL.
void Open(HMODULE plugin);

// Appends one line and writes it straight to disk, so it survives a crash.
void Write(const char* format, ...);
}
