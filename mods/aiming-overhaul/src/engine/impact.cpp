// Each bullet's impact on a surface, as the engine spawns its puff.
//
// See docs/docs/engine-internals/audio-runtime.md#fly-bys.
#include "engine/impact.h"

#include "dunia/inventory.h"
#include "dunia/memory.h"
#include "dunia/ray.h"
#include "engine/memory.h"
#include "fcse_api.h"

namespace {
    using Dunia::Field;
    namespace SPhysRayHit = Dunia::SPhysRayHit;

    Dunia::CWeaponFireBulletProperties::SpawnBulletPuffFn g_original = nullptr;

    AimingOverhaul::Impact::ImpactFn g_onImpact = nullptr;

    void __fastcall SpawnPuffDetour(uint8_t* properties, void* unused, void* const* shooter,
                                    const uint8_t* impact, char flag) {
        if (impact != nullptr) {
            g_onImpact(&Field<const float>(impact, SPhysRayHit::kPoint),
                       Field<const uint8_t>(impact, SPhysRayHit::kMaterial));
        }
        g_original(properties, unused, shooter, impact, flag);
    }
}

bool AimingOverhaul::Impact::Install(ImpactFn onImpact) {
    g_onImpact = onImpact;
    if (!Hook(Dunia::CWeaponFireBulletProperties::SpawnBulletPuff.address(), &SpawnPuffDetour, &g_original)) {
        FCSE::ApiPointer()->Log("impact: the bullets' impacts cannot be hooked, so no dirt flies "
                                "in the eye");
        return false;
    }
    return true;
}
