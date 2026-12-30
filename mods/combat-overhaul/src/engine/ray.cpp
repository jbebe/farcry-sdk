// Rays cast into the physics world. See ray.h.
#include "engine/ray.h"

#include "engine/memory.h"
#include "fcse_api.h"

#include <cstdint>

namespace {
    // The hits a cast hands back: the hits, how many, and whether the storage is its own.
    struct Hits {
        const void* data;
        uint32_t size;
        uint32_t capacity;
    };
    constexpr uint32_t kBorrowed = 1;

    // CPhysQueryFilter: its vtable, the layers it lets hit, and a system group to skip.
    struct Filter {
        void* vtable;
        uint32_t layers;
        uint32_t group;
    };
    // The ground and solid things, no bodies.
    constexpr uint32_t kSightLayers = 0x33;
    // The closest hit only, and nothing cast outside the world.
    constexpr uint32_t kClosest = 1 | 4;

    // CPhysicsSystem::CastRay(from, delta, hits, filter, ignored, flags), __thiscall on the system,
    // and the filter's constructor (layers, group).
    using CastRayFn = void(__fastcall*)(void* system, void* unused, const float* from, const float* delta,
                                        Hits* hits, const Filter* filter, void* ignored, uint32_t flags);
    using FilterFn = Filter*(__fastcall*)(Filter* filter, void* unused, uint32_t layers, uint32_t group);
    FCSE::Relocation<CastRayFn> g_castRay{FCSE::Uplay(0x0048DD30)};
    FCSE::Relocation<FilterFn> g_makeFilter{FCSE::Uplay(0x0048EC40)};
    FCSE::Relocation<void**> g_system{FCSE::Uplay(0x01613D60)};
    // The engine's free, for the hits a cast hands back.
    FCSE::Relocation<void(__cdecl*)(const void* memory)> g_free{FCSE::Uplay(0x00228AD0)};

    bool g_installed = false;
    Filter g_sightFilter = {};
}

namespace CombatOverhaul::Ray {

bool Install() {
    g_installed = g_castRay && g_makeFilter && g_system && g_free;
    if (g_installed) {
        g_makeFilter(&g_sightFilter, nullptr, kSightLayers, 0);
    } else {
        FCSE::Logf("ray: the physics ray cast was not found in this build");
    }
    return g_installed;
}

bool Clear(const float from[3], const float direction[3], float length) {
    void* system = g_installed ? *g_system.get() : nullptr;
    if (system == nullptr) {
        return true;
    }
    const float delta[3] = {direction[0] * length, direction[1] * length, direction[2] * length};
    Hits hits = {};
    g_castRay(system, nullptr, from, delta, &hits, &g_sightFilter, nullptr, kClosest);
    if (hits.data != nullptr && (hits.capacity & kBorrowed) == 0) {
        g_free(hits.data);
    }
    return hits.size == 0;
}

}
