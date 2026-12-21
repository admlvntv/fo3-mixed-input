#include "settings.h"

#include "log.h"

#include <cstdlib>
#include <string>

namespace
{
float ReadFloat(const std::wstring& path, const wchar_t* section, const wchar_t* key,
                float fallback)
{
    wchar_t text[64];
    GetPrivateProfileStringW(section, key, L"", text, 64, path.c_str());
    if (text[0] == L'\0')
        return fallback;

    wchar_t* end = nullptr;
    const float value = std::wcstof(text, &end);
    if (end == text)
    {
        log_file::Write("settings: %ls is not a number, using %g", key, fallback);
        return fallback;
    }
    return value;
}
}

Settings LoadSettings(HMODULE plugin)
{
    Settings settings;

    wchar_t path[MAX_PATH];
    const DWORD length = GetModuleFileNameW(plugin, path, MAX_PATH);
    if (length == 0 || length == MAX_PATH)
    {
        log_file::Write("settings: no plugin path, using defaults");
        return settings;
    }

    std::wstring iniPath(path, length);
    iniPath.replace(iniPath.find_last_of(L'.'), std::wstring::npos, L".ini");
    if (GetFileAttributesW(iniPath.c_str()) == INVALID_FILE_ATTRIBUTES)
        log_file::Write("settings: no %ls, using defaults", iniPath.c_str());

    settings.mouseScaleX = ReadFloat(iniPath, L"Look", L"fMouseScaleX", settings.mouseScaleX);
    settings.mouseScaleY = ReadFloat(iniPath, L"Look", L"fMouseScaleY", settings.mouseScaleY);
    settings.mouseIgnoreZoom = GetPrivateProfileIntW(L"Look", L"bMouseIgnoreZoom",
                                                     settings.mouseIgnoreZoom, iniPath.c_str()) != 0;
    settings.mapMouse =
        GetPrivateProfileIntW(L"Map", L"bMapMouse", settings.mapMouse, iniPath.c_str()) != 0;
    settings.mapMouseScale = ReadFloat(iniPath, L"Map", L"fMapMouseScale", settings.mapMouseScale);
    settings.tuningLog =
        GetPrivateProfileIntW(L"Debug", L"bTuningLog", settings.tuningLog, iniPath.c_str()) != 0;
    log_file::Write("settings: fMouseScaleX=%g fMouseScaleY=%g bMouseIgnoreZoom=%d bTuningLog=%d",
                    settings.mouseScaleX, settings.mouseScaleY, settings.mouseIgnoreZoom,
                    settings.tuningLog);
    log_file::Write("settings: bMapMouse=%d fMapMouseScale=%g", settings.mapMouse,
                    settings.mapMouseScale);
    return settings;
}
