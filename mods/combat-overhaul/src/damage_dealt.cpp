// Damage dealt: the player's bullet on a soldier, a civilian or a buddy takes its gun's own share of the
// round's damage, the CombatOverhaul.PlayerDamage of the gun's entity data (data\weapons.py). A gun
// without one, a soldier's bullet and every other hit take the round's alone.
#include "dunia/ai.h"
#include "dunia/inventory.h"
#include "engine/damage.h"
#include "engine/game.h"
#include "engine/memory.h"
#include "fcse_api.h"

#include <cstdint>

using namespace CombatOverhaul;

namespace {
    // __thiscall with one stack argument and with three, which free functions spell __fastcall.
    using ApplyBulletFn = void(__fastcall*)(uint8_t* strategy, void* unused, const uint8_t* bullet);
    using LocationFn = float(__fastcall*)(void* service, void* unused, void* receiver, const uint8_t* stim,
                                          float damage);

    // CWeaponFireBulletStrategy::ApplyDelayBullet, which lands one fired bullet, and
    // CFCXCountersService::ApplyLocationMultiplier, which every hit's damage passes through.
    FCSE::Relocation<ApplyBulletFn> g_applyBullet{FCSE::Uplay(0x00115680)};
    FCSE::Relocation<LocationFn> g_location{FCSE::Uplay(0x007645E0)};
    ApplyBulletFn g_originalApplyBullet = nullptr;
    LocationFn g_originalLocation = nullptr;
    Dunia::CFCXCountersComponentAI::DamageHealthFn g_originalSoldierDamage = nullptr;

    // The CWeapon whose bullet is landing; then its stim on a soldier that takes a share, and the share.
    thread_local void* t_gun = nullptr;
    thread_local const uint8_t* t_stim = nullptr;
    thread_local float t_share = 1.0f;

    void __fastcall ApplyBulletDetour(uint8_t* strategy, void* unused, const uint8_t* bullet) {
        t_gun = Read<void*>(strategy, Dunia::CWeaponFireBulletStrategy::kWeapon);
        g_originalApplyBullet(strategy, unused, bullet);
        t_gun = nullptr;
    }

    void __fastcall SoldierDamageDetour(void* counters, void* unused, const uint8_t* stim) {
        if (t_gun != nullptr && Damage::FromGun(stim) && Damage::ByPlayer(stim) &&
            FCSE::ApiPointer()->EntityData->GetFloat(Game::EntityOf(t_gun), "CombatOverhaul.PlayerDamage",
                                                     &t_share)) {
            t_stim = stim;
        }
        g_originalSoldierDamage(counters, unused, stim);
        t_stim = nullptr;
    }

    float __fastcall LocationDetour(void* service, void* unused, void* receiver, const uint8_t* stim,
                                    float damage) {
        const float taken = g_originalLocation(service, unused, receiver, stim, damage);
        return stim == t_stim ? taken * t_share : taken;
    }
}

void InstallDamageDealt() {
    if (!Hook(g_location, &LocationDetour, &g_originalLocation) ||
        !Hook(g_applyBullet, &ApplyBulletDetour, &g_originalApplyBullet) ||
        !Hook(Dunia::CFCXCountersComponentAI::DamageHealth, &SoldierDamageDetour, &g_originalSoldierDamage)) {
        FCSE::Logf("damage dealt: the soldiers' damage was not found in this build");
    }
}
