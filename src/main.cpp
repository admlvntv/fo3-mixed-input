// Entry points FOSE calls. New to the code? notes/architecture.md walks through a
// run step by step and says what each file does.

#include "fose_api.h"
#include "log.h"
#include "look_hook.h"
#include "map_hook.h"
#include "settings.h"
#include "tuning_log.h"
#include "version.h"

#include <windows.h>

namespace
{
constexpr char kPluginName[] = "fo3_mixed_input";
// Raise both for every release: the number goes to FOSE, the name to the log.
// The name matches the release tag without its v.
constexpr std::uint32_t kPluginVersion = 2;
constexpr char kPluginVersionName[] = "1.0.1";

HMODULE g_module = nullptr;
}

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
        g_module = instance;
    return TRUE;
}

// Both functions are exported undecorated through exports.def.
extern "C" bool __cdecl FOSEPlugin_Query(const FOSEInterface* fose, PluginInfo* info)
{
    info->infoVersion = PluginInfo::kInfoVersion;
    info->name = kPluginName;
    info->version = kPluginVersion;

    if (fose->isEditor)
        return false;

    log_file::Open(g_module);
    log_file::Write("%s version %s", kPluginName, kPluginVersionName);
    log_file::Write("exe file version: %s", GetExeFileVersion().c_str());
    log_file::Write("FOSE version: 0x%08X, runtime version: 0x%08X", fose->foseVersion,
                    fose->runtimeVersion);

    if (fose->runtimeVersion != kRuntimeVersion_1_7_0_3)
    {
        log_file::Write("query: FAILED, unsupported runtime (need 0x%08X, exe 1.7.0.3)",
                        kRuntimeVersion_1_7_0_3);
        return false;
    }

    log_file::Write("query: ok");
    return true;
}

extern "C" bool __cdecl FOSEPlugin_Load(const FOSEInterface*)
{
    const Settings settings = LoadSettings(g_module);
    InitTuningLog(settings);
    // A failed hook leaves the game as it was; the plugin stays loaded so the
    // log says why.
    InstallLookHook(settings);
    InstallMapHook(settings);
    log_file::Write("load: ok");
    return true;
}
