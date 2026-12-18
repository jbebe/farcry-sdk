// Weapon Customization - attachments and fire modes for the player's guns. See README.md.
#include "customization.h"
#include "devtools_api.h"
#include "fcse_api.h"
#include "sights_window.h"

extern "C" __declspec(dllexport) bool FCSE_Load(const FCSE_PluginAPI* api) {
    return api->apiVersion == FCSE_API_VERSION && FCSE::Bind(api) && WeaponCustomization::Install();
}

// Runs after every plugin's FCSE_Load, so DevTools has loaded by now if it is installed at all.
extern "C" __declspec(dllexport) void FCSE_OnRegisterFunctions(const FCSE_PluginAPI*) {
    DevTools::Overlay::AddWindow("Weapon Customization", 460.0f, 200.0f,
                                 &WeaponCustomization::SightsWindow::Draw);
}
