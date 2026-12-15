// See sight_effects.h, and docs/docs/engine-internals/first-person-aiming.md, "The scope's post
// effect" and "Where a first-person shot goes".
#include "sight_effects.h"

#include "dunia/inventory.h"
#include "engine/aim.h"
#include "engine/memory.h"
#include "fcse_api.h"

#include <atomic>
#include <excpt.h>

namespace {
    using AimingOverhaul::Field;

    // In a weapon's properties, the post effect's id, -1 for none.
    constexpr ptrdiff_t kIronsightEffect = 0x128;
    constexpr uint32_t kNone = 0xFFFFFFFFu;

    // The properties whose effect is taken off, and the id they had.
    uint8_t* g_effectOf = nullptr;
    uint32_t g_effectStock = 0;

    // The weapon last followed, and whether a scope the plugin draws was on it.
    uint8_t* g_followed = nullptr;
    std::atomic<bool> g_scopeDrawn{false};

    uint8_t* PropertiesOf(uint8_t* weapon) {
        __try {
            uint8_t* state =
                weapon != nullptr ? Field<uint8_t*>(weapon, Dunia::CWeapon::kImplementation) : nullptr;
            return state != nullptr ? Field<uint8_t*>(state, Dunia::SWeaponImpl::kProperties)
                                    : nullptr;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return nullptr;
        }
    }

    void WriteEffect(uint8_t* properties, uint32_t id) {
        __try {
            Field<uint32_t>(properties, kIronsightEffect) = id;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
    }

    void PutEffectBack() {
        if (g_effectOf != nullptr) {
            WriteEffect(g_effectOf, g_effectStock);
            g_effectOf = nullptr;
        }
    }

    // The noise a shot's direction is bent by, in the fire data; the iron-sight ones are at these
    // offsets, standing and crouched.
    using SpreadFn = uint8_t*(__fastcall*)(uint8_t* strategy, void* unused, uint8_t* pawn);
    FCSE::Relocation<SpreadFn> g_spread{FCSE::Uplay(0x0010EC30)};
    SpreadFn g_originalSpread = nullptr;
    constexpr ptrdiff_t kSightSpread[] = {0x30C, 0x378};

    // A noise of all zeros, which bends nothing and is never updated: the player's shots take it in
    // place of the iron-sight noise while a scope is drawn, so the gun's own is never written.
    constexpr size_t kNoiseSize = 0x6C;
    alignas(16) uint8_t g_still[kNoiseSize] = {};

    uint8_t* __fastcall SpreadDetour(uint8_t* strategy, void* unused, uint8_t* pawn) {
        uint8_t* noise = g_originalSpread(strategy, unused, pawn);
        if (noise == nullptr || !g_scopeDrawn || pawn != AimingOverhaul::Aim::PlayerPawn()) {
            return noise;
        }
        const ptrdiff_t at =
            noise - Field<uint8_t*>(strategy, Dunia::CWeaponFireBulletStrategy::kProperties);
        return at == kSightSpread[0] || at == kSightSpread[1] ? g_still : noise;
    }
}

bool AimingOverhaul::SightEffects::Install() {
    if (!g_spread || !Hook(g_spread.address(), &SpreadDetour, &g_originalSpread)) {
        FCSE::ApiPointer()->Log("sight effects: the shot's spread cannot be hooked, so a scope "
                                "shoots with the gun's iron-sight spread");
        return false;
    }
    return true;
}

void AimingOverhaul::SightEffects::Follow(uint8_t* weapon, bool scopeDrawn, bool dataChanged) {
    if (!dataChanged && weapon == g_followed && scopeDrawn == g_scopeDrawn) {
        return;
    }
    g_followed = weapon;
    g_scopeDrawn = scopeDrawn;
    uint8_t* properties = scopeDrawn ? PropertiesOf(weapon) : nullptr;
    if (properties == nullptr) {
        PutEffectBack();
        return;
    }
    if (properties != g_effectOf) {
        PutEffectBack();
        g_effectOf = properties;
        __try {
            g_effectStock = Field<uint32_t>(properties, kIronsightEffect);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            g_effectOf = nullptr;
            return;
        }
    }
    WriteEffect(properties, kNone);
}

void AimingOverhaul::SightEffects::Forget() {
    g_effectOf = nullptr;
    g_followed = nullptr;
}
