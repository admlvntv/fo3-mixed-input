#pragma once

#include <windows.h>

#include <string>

// The path of a file next to the plugin DLL with the DLL's name and the given
// extension, for example L".ini". Empty if the DLL's own path cannot be read.
std::wstring PluginFilePath(HMODULE plugin, const wchar_t* extension);
