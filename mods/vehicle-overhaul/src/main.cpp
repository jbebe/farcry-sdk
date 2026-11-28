// Vehicle Overhaul - driving in Far Cry 2. See README.md.
#include "devtools_api.h"
#include "drivetrain.h"
#include "fan.h"
#include "fcse_api.h"
#include "lights.h"
#include "paint.h"
#include "physics.h"
#include "player_sounds.h"
#include "real_vehicle.h"
#include "sounds.h"
#include "tuning.h"

extern "C" __declspec(dllexport) bool FCSE_Load(const FCSE_PluginAPI* api) {
    if (api->apiVersion != FCSE_API_VERSION || !FCSE::Bind(api)) {
        return false;
    }
    VehicleOverhaul::Tuning::Load();

    // Any loaded part leaves hooks live, so the plugin stays as long as one did. Without the pairing every
    // car keeps the game's physics.
    const bool paired = VehicleOverhaul::RealVehicle::Install();
    const bool physics = VehicleOverhaul::Physics::Install();
    const bool drivetrain = VehicleOverhaul::Drivetrain::Install();
    const bool sounds = VehicleOverhaul::Sounds::Install();
    const bool playerSounds = VehicleOverhaul::PlayerSounds::Install();
    const bool lights = VehicleOverhaul::Lights::Install();
    const bool fan = VehicleOverhaul::Fan::Install();
    VehicleOverhaul::Paint::Install();
    return paired || physics || drivetrain || sounds || playerSounds || lights || fan;
}

// Runs after every plugin's FCSE_Load, so DevTools has loaded by now if it is installed at all.
extern "C" __declspec(dllexport) void FCSE_OnRegisterFunctions(const FCSE_PluginAPI*) {
    DevTools::Overlay::AddWindow("Vehicle Overhaul", 460.0f, 560.0f, &VehicleOverhaul::Tuning::DrawWindow);
}
