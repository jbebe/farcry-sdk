// A suppressed gun in the player's hand shows no muzzle flash: ApplyDelayBullet spawns the flash particle
// (SpawnMuzzleFlash) and then asks for the shot's scene light (RequestMuzzleLight); both are skipped.
#include "engine/muzzle.h"

#include "dunia/entity.h"
#include "dunia/inventory.h"
#include "fcse_api.h"

namespace {
    namespace Strategy = Dunia::CWeaponFireBulletStrategy;

    WeaponCustomization::Muzzle::SuppressedFn g_suppressed = nullptr;
    Strategy::SpawnMuzzleFlashFn g_originalSpawn = nullptr;
    Strategy::RequestMuzzleLightFn g_originalLight = nullptr;

    // Whether the flash just asked for belongs to a suppressed gun; its light request follows at once.
    thread_local bool t_suppressed = false;

    void __fastcall SpawnDetour(uint8_t* strategy) {
        t_suppressed = g_suppressed(Dunia::Field<const void*>(strategy, Strategy::kWeapon));
        if (!t_suppressed) {
            g_originalSpawn(strategy);
        }
    }

    void __fastcall LightDetour(void* manager, void* unused, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5,
                                uint32_t a6, uint32_t a7, uint32_t a8, uint32_t a9, uint32_t a10, uint32_t a11) {
        if (!t_suppressed) {
            g_originalLight(manager, unused, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11);
        }
    }
}

namespace WeaponCustomization::Muzzle {

void Install(SuppressedFn suppressed) {
    g_suppressed = suppressed;
    const bool hooked =
        Strategy::SpawnMuzzleFlash && Strategy::RequestMuzzleLight &&
        FCSE::ApiPointer()->Hook(reinterpret_cast<void*>(Strategy::SpawnMuzzleFlash.address()),
                                 reinterpret_cast<void*>(&SpawnDetour), reinterpret_cast<void**>(&g_originalSpawn)) &&
        FCSE::ApiPointer()->Hook(reinterpret_cast<void*>(Strategy::RequestMuzzleLight.address()),
                                 reinterpret_cast<void*>(&LightDetour), reinterpret_cast<void**>(&g_originalLight));
    if (!hooked) {
        FCSE::Logf("muzzle: the muzzle flash or its light could not be hooked - a suppressed gun keeps them");
    }
}

}
