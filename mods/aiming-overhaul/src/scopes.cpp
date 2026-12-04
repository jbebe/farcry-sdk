// A scope's look is entity data on its weapon's archetype, which the weapon fragments in
// layer\mods\ give it (written by data\fragments.py); its place is read from the weapon's mesh.
#include "scopes.h"

#include "engine/aim.h"
#include "engine/memory.h"
#include "fcse_api.h"
#include "shape_ar16.h"
#include "shape_mgl140.h"

#include <atomic>
#include <cstring>
#include <iterator>

namespace {
    using AimingOverhaul::Scopes::Scope;

    // The eyepiece shapes a scope's data can name.
    struct NamedShape {
        const char* name;
        std::span<const BYTE> shape;
    };
    constexpr NamedShape kShapes[] = {{"ar16", g_ar16Shape}, {"mgl140", g_mgl140Shape}};

    // The weapon last followed and its entity, and whether its data says the plugin draws its scope
    // but its mesh is still to be read.
    uint8_t* g_weapon = nullptr;
    void* g_entity = nullptr;
    bool g_unread = false;

    // The scope being read, and the ones before it, which the render thread can still be using.
    Scope g_scopes[4] = {};
    size_t g_reading = 0;
    std::atomic<const Scope*> g_inHand{nullptr};

    // The shape called `name`, or null, and logged.
    const NamedShape* ShapeCalled(const char* name) {
        for (const NamedShape& shape : kShapes) {
            if (std::strcmp(shape.name, name) == 0) {
                return &shape;
            }
        }
        FCSE::Logf("scopes: %s: no eyepiece shape is called \"%s\"",
                   AimingOverhaul::Aim::WeaponName(), name);
        return nullptr;
    }

    // The scope the entity's data describes, if it names a reticle.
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
        char name[32];
        if (data->GetString(entity, "AimingOverhaul.ScopeShape", name, sizeof(name))) {
            const NamedShape* shape = ShapeCalled(name);
            if (shape == nullptr) {
                return false;
            }
            scope.shape = shape->shape;
        }
        data->GetFloat(entity, "AimingOverhaul.ScopeRim", &scope.rim);
        data->GetFloat(entity, "AimingOverhaul.ScopeLensX", &scope.lensX);
        data->GetFloat(entity, "AimingOverhaul.ScopeLensY", &scope.lensY);
        data->GetFloat(entity, "AimingOverhaul.ScopeRaise", &scope.raiseReach);
        data->GetFloat(entity, "AimingOverhaul.ScopeSize", &scope.size);
        int32_t mount = 1;
        data->GetInt(entity, "AimingOverhaul.ScopeMount", &mount);
        scope.mount = mount != 0;
        int32_t barrel = 0;
        data->GetInt(entity, "AimingOverhaul.ScopeBarrel", &barrel);
        scope.barrel = barrel != 0;
        return true;
    }
}

const Scope* AimingOverhaul::Scopes::Follow(uint8_t* weapon) {
    if (weapon != g_weapon) {
        g_weapon = weapon;
        g_entity = EntityOf(weapon);
        g_inHand = nullptr;
        g_reading = (g_reading + 1) % std::size(g_scopes);
        g_unread = g_entity != nullptr && ReadData(g_entity, g_scopes[g_reading]);
    }
    if (!g_unread) {
        return g_inHand;
    }
    // The mesh can still be streaming in, so it is tried again each frame until it reads.
    Scope& reading = g_scopes[g_reading];
    if (WeaponMesh::Read(g_entity, reading.part) == nullptr) {
        g_unread = false;
        g_inHand = &reading;
    }
    return g_inHand;
}

const Scope* AimingOverhaul::Scopes::InHand() {
    return g_inHand;
}
