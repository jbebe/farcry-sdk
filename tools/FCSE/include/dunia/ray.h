// The physics world's ray casts: the world, its collision filter and the hits a cast hands back.
#pragma once

#include <cstddef>
#include <cstdint>

#include "dunia/memory.h"
#include "fcse_api.h"

namespace Dunia::CPhysCollisionFilter {

// Which layers a ray may hit, and a system group to skip.
struct Filter {
    void* vtable;
    uint32_t layers;
    uint32_t group;
};
static_assert(sizeof(Filter) == 0x0C, "the engine's own filter");

// The layers the engine's particle entities cast against.
inline constexpr uint32_t kParticleLayers = 0x5BB;

// Builds a filter in `filter` and returns it.
using ConstructFn = Filter*(__fastcall*)(Filter * filter, void* unused, uint32_t layers,
                                         uint32_t group);
inline FCSE::Relocation<ConstructFn> Construct{FCSE::Uplay(0x0048EC40)};

}

namespace Dunia::CPhysWorld {

// What a cast hands back: the hits, how many, and the storage's capacity, whose bit 0 says the
// storage is not the cast's to free.
struct RayHits {
    const void* data;
    uint32_t size;
    uint32_t capacity;
};
static_assert(sizeof(RayHits) == 0x0C, "the engine's own hit vector");

inline constexpr uint32_t kHitsBorrowed = 1;

// Cast flags: only the closest hit, and nothing for a ray that starts or ends outside the world.
inline constexpr uint32_t kRayClosestOnly = 1;
inline constexpr uint32_t kRayInWorld = 4;

// Casts the ray from `from` along `delta`; `ignored` is a vector of physics entities to skip, or
// null.
using RayCheckFn = void(__fastcall*)(void* world, void* unused, const float* from,
                                     const float* delta, RayHits* hits,
                                     const CPhysCollisionFilter::Filter* filter,
                                     const void* ignored, uint32_t flags);
inline FCSE::Relocation<RayCheckFn> RayCheck{FCSE::Uplay(0x0048DD30)};

// Where the game keeps its one physics world.
inline FCSE::Relocation<void**> InstancePointer{FCSE::Uplay(0x01613D60)};

// The physics world, or null.
inline void* Instance() {
    return InstancePointer ? *InstancePointer.get() : nullptr;
}

}

namespace Dunia::SPhysRayHit {

// Where a ray met a surface, a Vec3, and the logic material there, its `disId` in
// databases\materials\logicmaterials.xml.
inline constexpr ptrdiff_t kPoint = 0x00;
inline constexpr ptrdiff_t kMaterial = 0x21;

}
