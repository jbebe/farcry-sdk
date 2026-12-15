// Weapon Customization - attachments and fire modes for the player's guns. See README.md.
#include "customization.h"
#include "fcse_api.h"

extern "C" __declspec(dllexport) bool FCSE_Load(const FCSE_PluginAPI* api) {
    return api->apiVersion == FCSE_API_VERSION && FCSE::Bind(api) && WeaponCustomization::Install();
}
