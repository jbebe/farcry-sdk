// Outpost Overhaul - guard posts that change sides and fuller patrols. See README.md.
#include "engine/counters.h"
#include "engine/entity.h"
#include "engine/game.h"
#include "engine/ghost.h"
#include "engine/hud.h"
#include "engine/marker.h"
#include "engine/pawn_agent.h"
#include "engine/sound.h"
#include "fcse_api.h"
#include "patrols.h"
#include "posts.h"

#include <iterator>

namespace {
    using namespace OutpostOverhaul;

    void __cdecl OnResetDaysChanged(const FCSE_SettingValue* value, void*) { Posts::SetResetDays(value->asSlider); }

    void __cdecl OnFootShareChanged(const FCSE_SettingValue* value, void*) { Patrols::SetFootShare(value->asSlider); }

    void __cdecl OnCivilianShareChanged(const FCSE_SettingValue* value, void*) {
        Patrols::SetCivilianShare(value->asSlider);
    }

    void Tick() {
        Posts::Tick();
        Patrols::Tick();
    }
}

extern "C" __declspec(dllexport) bool FCSE_Load(const FCSE_PluginAPI* api) {
    // The frame's tick is hooked last, after everything it drives.
    if (api->apiVersion != FCSE_API_VERSION || !FCSE::Bind(api) || !Entity::Install() || !Marker::Install() ||
        !Counters::Install() || !PawnAgent::Install() || !Ghost::Install() || !Game::Install(&Tick)) {
        return false;
    }
    Hud::Install();
    Sound::Install();

    const FCSE_Setting settings[] = {
        {"ResetDays", FCSE_SLIDER(7), &OnResetDaysChanged, nullptr, nullptr, 0, 1, 30},
        {"FootShare", FCSE_SLIDER(50), &OnFootShareChanged, nullptr, nullptr, 0, 0, 100},
        {"CivilianShare", FCSE_SLIDER(25), &OnCivilianShareChanged, nullptr, nullptr, 0, 0, 100},
    };
    api->RegisterSettings("OutpostOverhaul", settings, std::size(settings));
    return true;
}
