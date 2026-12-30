// A sight's look is entity data on its weapon's archetype, which the weapon fragments in layer\mods\
// give it (written by data\fragments.py), or Weapon Customization sets on the gun in hand.
#include "scopes.h"

#include "engine/memory.h"
#include "fcse_api.h"

#include <atomic>
#include <iterator>

namespace {
    using AimingOverhaul::Scopes::Scope;

    // The weapon last followed.
    uint8_t* g_weapon = nullptr;

    // The sight being read, and the ones before it, which the render thread can still be using.
    Scope g_scopes[4] = {};
    size_t g_reading = 0;
    std::atomic<const Scope*> g_inHand{nullptr};

    // The sight the entity's data describes, if it names a reticle.
    bool ReadData(void* entity, Scope& scope) {
        const FCSE_EntityDataAPI* data = FCSE::ApiPointer()->EntityData;
        scope = {};
        if (!data->GetString(entity, "AimingOverhaul.ScopeReticle", scope.reticle,
                             sizeof(scope.reticle))) {
            return false;
        }
        int32_t lit = 0;
        data->GetInt(entity, "AimingOverhaul.ScopeReticleLit", &lit);
        scope.lit = lit != 0;
        data->GetFloat(entity, "AimingOverhaul.ScopeOcularX", &scope.ocular[0]);
        data->GetFloat(entity, "AimingOverhaul.ScopeOcularY", &scope.ocular[1]);
        data->GetFloat(entity, "AimingOverhaul.ScopeOcularZ", &scope.ocular[2]);
        data->GetFloat(entity, "AimingOverhaul.ScopeOcularRadius", &scope.ocularRadius);
        int32_t free = 0;
        data->GetInt(entity, "AimingOverhaul.ScopeFree", &free);
        scope.free = free != 0;
        int32_t borrowed = 0;
        data->GetInt(entity, "AimingOverhaul.ScopeBorrowed", &borrowed);
        scope.borrowed = borrowed != 0;
        data->GetFloat(entity, "AimingOverhaul.ScopeExitPupil", &scope.exitPupil);
        data->GetFloat(entity, "AimingOverhaul.ScopeTintR", &scope.tint[0]);
        data->GetFloat(entity, "AimingOverhaul.ScopeTintG", &scope.tint[1]);
        data->GetFloat(entity, "AimingOverhaul.ScopeTintB", &scope.tint[2]);
        int32_t holo = 0;
        data->GetInt(entity, "AimingOverhaul.Holo", &holo);
        scope.holo = holo != 0;
        data->GetFloat(entity, "AimingOverhaul.HoloWindow.X", &scope.window.x);
        data->GetFloat(entity, "AimingOverhaul.HoloWindow.Y", &scope.window.y);
        data->GetFloat(entity, "AimingOverhaul.HoloWindow.Z", &scope.window.z);
        data->GetFloat(entity, "AimingOverhaul.HoloWindow.HalfWidth", &scope.window.halfWidth);
        data->GetFloat(entity, "AimingOverhaul.HoloWindow.HalfHeight", &scope.window.halfHeight);
        return true;
    }
}

const Scope* AimingOverhaul::Scopes::Follow(uint8_t* weapon, bool dataChanged) {
    if (weapon != g_weapon || dataChanged) {
        g_weapon = weapon;
        void* entity = EntityOf(weapon);
        g_reading = (g_reading + 1) % std::size(g_scopes);
        Scope& reading = g_scopes[g_reading];
        g_inHand = entity != nullptr && ReadData(entity, reading) ? &reading : nullptr;
    }
    return g_inHand;
}

const Scope* AimingOverhaul::Scopes::InHand() {
    return g_inHand;
}

uint8_t* AimingOverhaul::Scopes::Weapon() {
    return g_weapon;
}

void AimingOverhaul::Scopes::Forget() {
    g_weapon = nullptr;
    g_inHand = nullptr;
}
