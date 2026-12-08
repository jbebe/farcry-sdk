// Wristwatch - a watch on the left wrist for Far Cry 2. See README.md.
#include "watch.h"
#include "fcse_api.h"

#include <iterator>

namespace {
    void __cdecl OnFastForwardChanged(const FCSE_SettingValue* value, void*) {
        Wristwatch::SetFastForward(value->asCheckbox);
    }
}

extern "C" __declspec(dllexport) bool FCSE_Load(const FCSE_PluginAPI* api) {
    if (api->apiVersion != FCSE_API_VERSION || !FCSE::Bind(api) || !Wristwatch::Install()) {
        return false;
    }

    const FCSE_Setting settings[] = {
        {"Fast-forward from the watch", FCSE_CHECKBOX(true), &OnFastForwardChanged, nullptr},
    };
    api->RegisterSettings("Wristwatch", settings, std::size(settings));
    return true;
}
