// CWeaponFireBulletStrategy::SpawnMuzzleFlash asks its weapon's graphic component for the world matrix
// of the muzzle bone and spawns the particle there; the matrix's second row is the bone's Y axis, the
// way the barrel points.
#include "engine/muzzle.h"

#include "dunia/entity.h"
#include "dunia/inventory.h"
#include "fcse_api.h"

#include <cmath>

namespace {
    namespace Strategy = Dunia::CWeaponFireBulletStrategy;

    WeaponCustomization::Muzzle::ReachFn g_reachFor = nullptr;
    Strategy::SpawnMuzzleFlashFn g_originalSpawn = nullptr;
    Dunia::CGraphicComponent::GetNodeWorldMatrixFn g_originalMatrix = nullptr;

    // While a flash is spawning: how far to move it, and the muzzle bone it is spawned at.
    thread_local float t_reach = 0.0f;
    thread_local int32_t t_node = -1;

    void __fastcall SpawnDetour(uint8_t* strategy) {
        t_reach = g_reachFor(Dunia::Field<const void*>(strategy, Strategy::kWeapon));
        t_node = Dunia::Field<int32_t>(strategy, Strategy::kMuzzleNode);
        g_originalSpawn(strategy);
        t_reach = 0.0f;
    }

    bool __fastcall MatrixDetour(uint8_t* component, void* unused, int32_t node, float* matrix) {
        const bool found = g_originalMatrix(component, unused, node, matrix);
        if (t_reach != 0.0f && node == t_node && found) {
            const float length = std::sqrt(matrix[4] * matrix[4] + matrix[5] * matrix[5] + matrix[6] * matrix[6]);
            if (length > 0.0f) {
                const float scale = t_reach / length;
                matrix[12] += matrix[4] * scale;
                matrix[13] += matrix[5] * scale;
                matrix[14] += matrix[6] * scale;
            }
        }
        return found;
    }
}

namespace WeaponCustomization::Muzzle {

void Install(ReachFn reachFor) {
    g_reachFor = reachFor;
    const bool hooked =
        Strategy::SpawnMuzzleFlash && Dunia::CGraphicComponent::GetNodeWorldMatrix &&
        FCSE::ApiPointer()->Hook(reinterpret_cast<void*>(Strategy::SpawnMuzzleFlash.address()),
                                 reinterpret_cast<void*>(&SpawnDetour), reinterpret_cast<void**>(&g_originalSpawn)) &&
        FCSE::ApiPointer()->Hook(reinterpret_cast<void*>(Dunia::CGraphicComponent::GetNodeWorldMatrix.address()),
                                 reinterpret_cast<void*>(&MatrixDetour),
                                 reinterpret_cast<void**>(&g_originalMatrix));
    if (!hooked) {
        FCSE::Logf("muzzle: the muzzle flash could not be hooked - a suppressor's flash stays at the muzzle");
    }
}

}
