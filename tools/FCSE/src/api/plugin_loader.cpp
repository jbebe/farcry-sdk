#include "api/plugin_loader.h"

#include "caller_identity.h"
#include "log.h"
#include "util/dir_walk.h"
#include "util/win_string.h"

#include <windows.h>

#include <vector>

namespace FCSE {

namespace {
    // Only the callback is retained per plugin. The HMODULE is deliberately never released - a
    // plugin's hooks and patches outlive FCSE's own loading phase - and nothing needs the handle
    // back to arrange that, so there is nothing else worth keeping.
    std::vector<FCSE_OnRegisterFunctionsFn> g_onRegisterCallbacks;
    std::vector<std::string> g_loadedNames;
    const FCSE_PluginAPI* g_api = nullptr;

    // Collects every *.dll under `directory`, at any depth, so a mod can ship as a folder holding
    // its DLL alongside whatever else it needs rather than scattering files into a shared
    // bin\plugins\ root.
    std::vector<std::wstring> CollectDlls(const std::wstring& directory) {
        std::vector<std::wstring> found;
        WalkDirectory(directory, [&found](const std::wstring& path, const std::wstring& name) {
            if (HasExtensionI(name, L".dll")) {
                found.push_back(path);
            }
        });
        return found;
    }
}

void PluginLoader::LoadAll(const FCSE_PluginAPI* api, const std::wstring& pluginsDirectory) {
    g_api = api;

    // Fine if it already exists; a missing plugins\ folder just means "no plugins installed yet".
    CreateDirectoryW(pluginsDirectory.c_str(), nullptr);

    const std::vector<std::wstring> pluginPaths = CollectDlls(pluginsDirectory);
    if (pluginPaths.empty()) {
        Log::Loader("no plugin DLLs found in " + Narrow(pluginsDirectory));
        return;
    }

    for (const std::wstring& pluginPath : pluginPaths) {
        const auto loadFailed = [&pluginPath](const char* call) {
            const DWORD error = GetLastError();
            Log::Loader("failed to load plugin " + Narrow(pluginPath) + ", " + call + " error " +
                        std::to_string(error));
        };

        // Mapped without running its DllMain, so a DLL that is no plugin is skipped untouched.
        HMODULE image = LoadLibraryExW(pluginPath.c_str(), nullptr, DONT_RESOLVE_DLL_REFERENCES);
        if (image == nullptr) {
            loadFailed("LoadLibraryExW");
            continue;
        }
        std::string name = ResolveCallerModuleName(reinterpret_cast<void*>(image));
        const bool isPlugin = GetProcAddress(image, "FCSE_Load") != nullptr;
        FreeLibrary(image);
        if (!isPlugin) {
            Log::Loader("plugin '" + name + "' has no FCSE_Load export, skipped");
            continue;
        }

        HMODULE hPlugin = LoadLibraryW(pluginPath.c_str());
        if (hPlugin == nullptr) {
            loadFailed("LoadLibraryW");
            continue;
        }
        auto loadFn = reinterpret_cast<FCSE_LoadFn>(GetProcAddress(hPlugin, "FCSE_Load"));
        if (!loadFn(api)) {
            Log::Loader("plugin '" + name + "' FCSE_Load returned false, unloading");
            FreeLibrary(hPlugin);
            continue;
        }

        auto onRegister = reinterpret_cast<FCSE_OnRegisterFunctionsFn>(
            GetProcAddress(hPlugin, "FCSE_OnRegisterFunctions"));

        if (onRegister != nullptr) {
            g_onRegisterCallbacks.push_back(onRegister);
        }
        g_loadedNames.push_back(name);
        Log::Loader("plugin '" + name + "' loaded" +
                    (onRegister == nullptr ? " (no FCSE_OnRegisterFunctions export)" : ""));
    }
}

void PluginLoader::RunOnRegisterFunctions() {
    for (FCSE_OnRegisterFunctionsFn onRegister : g_onRegisterCallbacks) {
        onRegister(g_api);
    }
}

const std::vector<std::string>& PluginLoader::LoadedNames() { return g_loadedNames; }

} // namespace FCSE
