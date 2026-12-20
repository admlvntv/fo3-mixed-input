#pragma once

// The part of the FOSE plugin ABI this plugin uses, transcribed from
// src/fose/fose/PluginAPI.h and src/fose/fose_common/fose_version.h in the
// FOSE v1.3 beta 2 source (vendor/fose). Interfaces we do not call are void*.

#include <cstddef>
#include <cstdint>

struct FOSEInterface
{
    std::uint32_t foseVersion;
    std::uint32_t runtimeVersion;
    std::uint32_t editorVersion;
    std::uint32_t isEditor;
    void* RegisterCommand;
    void* SetOpcodeBase;
    void* QueryInterface;
    void* GetPluginHandle;
    void* RegisterTypedCommand;
    void* GetRuntimeDirectory;
    std::uint32_t isNogore;
};

struct PluginInfo
{
    static constexpr std::uint32_t kInfoVersion = 1;

    std::uint32_t infoVersion;
    const char* name;
    std::uint32_t version;
};

static_assert(sizeof(void*) == 4, "FOSE plugins are 32-bit");
static_assert(sizeof(FOSEInterface) == 44);
static_assert(sizeof(PluginInfo) == 12);

// FALLOUT_VERSION_1_7: MAKE_FALLOUT_VERSION(1, 7, 3), i.e. the 1.7.0.3 exe.
constexpr std::uint32_t kRuntimeVersion_1_7_0_3 = 0x01070030;
