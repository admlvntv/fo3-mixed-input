#include "plugin_path.h"

std::wstring PluginFilePath(HMODULE plugin, const wchar_t* extension)
{
    wchar_t path[MAX_PATH];
    const DWORD length = GetModuleFileNameW(plugin, path, MAX_PATH);
    if (length == 0 || length == MAX_PATH)
        return {};

    std::wstring filePath(path, length);
    filePath.replace(filePath.find_last_of(L'.'), std::wstring::npos, extension);
    return filePath;
}
