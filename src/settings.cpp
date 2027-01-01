#include "settings.h"

#include "log.h"
#include "plugin_path.h"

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

bool ReadBool(const std::wstring& path, const wchar_t* section, const wchar_t* key, bool fallback)
{
    return GetPrivateProfileIntW(section, key, fallback, path.c_str()) != 0;
}
}

Settings LoadSettings(HMODULE plugin)
{
    Settings settings;

    const std::wstring path = PluginFilePath(plugin, L".ini");
    if (path.empty())
    {
        log_file::Write("settings: no plugin path, using defaults");
        return settings;
    }
    if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES)
        log_file::Write("settings: no %ls, using defaults", path.c_str());

    settings.mouseScaleX = ReadFloat(path, L"Look", L"fMouseScaleX", settings.mouseScaleX);
    settings.mouseScaleY = ReadFloat(path, L"Look", L"fMouseScaleY", settings.mouseScaleY);
    settings.mouseIgnoreZoom =
        ReadBool(path, L"Look", L"bMouseIgnoreZoom", settings.mouseIgnoreZoom);
    settings.mapMouse = ReadBool(path, L"Map", L"bMapMouse", settings.mapMouse);
    settings.mapMouseScale = ReadFloat(path, L"Map", L"fMapMouseScale", settings.mapMouseScale);
    settings.tuningLog = ReadBool(path, L"Debug", L"bTuningLog", settings.tuningLog);

    log_file::Write("settings: fMouseScaleX=%g fMouseScaleY=%g bMouseIgnoreZoom=%d bTuningLog=%d",
                    settings.mouseScaleX, settings.mouseScaleY, settings.mouseIgnoreZoom,
                    settings.tuningLog);
    log_file::Write("settings: bMapMouse=%d fMapMouseScale=%g", settings.mapMouse,
                    settings.mapMouseScale);
    return settings;
}
