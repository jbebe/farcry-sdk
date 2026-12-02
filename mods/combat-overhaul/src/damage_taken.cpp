// Damage taken: a gun hit on the player by difficulty, and the last health bar's cushion on Easy and
// Normal only.
#include "engine/damage.h"
#include "engine/game.h"
#include "engine/memory.h"
#include "fcse_api.h"

using namespace CombatOverhaul;

namespace {
    using ModifierFn = void(__fastcall*)(void* counters, void* unused, const uint8_t* stim, float* damage);
    using LastBarFn = void(__fastcall*)(void* counters, void* unused, float* damage);

    // CFCXCountersComponentPlayer::ApplyDamageModifierFromStim.
    FCSE::Relocation<ModifierFn> g_modifier{FCSE::Uplay(0x006A0920)};
    ModifierFn g_originalModifier = nullptr;

    // CFCXCountersComponentPlayerSP::ApplyDamageMultiplier.
    FCSE::Relocation<LastBarFn> g_lastBar{
        FCSE::Pattern("E8 ?? ?? ?? ?? 84 C0 74 14 8B 44 24 04 F3 0F 10 00 F3 0F 59 05 ?? ?? ?? ?? "
                      "F3 0F 11 00 C2 04 00")};
    LastBarFn g_originalLastBar = nullptr;

    // The share of a gun hit the player takes, by difficulty. Easy and Normal take the game's AK-47
    // hit over the real round's, 70.44 over 349.16 (data\weapons.py), so as many hits as in the game.
    constexpr float kGameShare = 70.44f / 349.16f;
    constexpr float kGunShare[] = {kGameShare, kGameShare, 1.0f, 2.5f};

    void __fastcall ModifierDetour(void* counters, void* unused, const uint8_t* stim, float* damage) {
        g_originalModifier(counters, unused, stim, damage);
        if (!Damage::FromGun(stim)) {
            return;
        }
        const Game::Difficulty difficulty = Game::CurrentDifficulty();
        if (difficulty != Game::kUnknown) {
            *damage *= kGunShare[difficulty];
        }
    }

    void __fastcall LastBarDetour(void* counters, void* unused, float* damage) {
        if (Game::CurrentDifficulty() < Game::kHardcore) {
            g_originalLastBar(counters, unused, damage);
        }
    }
}

void InstallDamageTaken() {
    if (!Hook(g_modifier, &ModifierDetour, &g_originalModifier)) {
        FCSE::Logf("damage taken: the player's damage modifier was not found in this build");
    }
    if (!Hook(g_lastBar, &LastBarDetour, &g_originalLastBar)) {
        FCSE::Logf("damage taken: the last health bar's damage multiplier was not found in this "
                   "build");
    }
}
