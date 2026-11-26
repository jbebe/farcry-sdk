// Fish shoals stay in the water at night, where the birds' flock climbs out of sight.
#include "shoals.h"

#include "engine/hook.h"
#include "fcse_api.h"

#include <cstddef>
#include <cstdint>

namespace {
    using FinalizeFn = void(__fastcall*)(uint8_t* boids, void* unused);

    // CBoidsComponent::Finalize, which makes each subgroup's graphic and animation components.
    FCSE::Relocation<FinalizeFn> g_finalize{FCSE::Pattern(
        "56 57 8B F9 33 F6 39 77 3C 76 1D EB 03 8D 49 00 56 8B CF E8 ?? ?? ?? ?? 56 8B CF E8 ?? ?? ?? ?? "
        "83 C6 01 3B 77 3C 72 E8 5F 5E C3")};
    FinalizeFn g_originalFinalize = nullptr;

    // The flock's fileDefaultModel, a path's CRC-32, and the rate its night climb grows by
    // (docs/docs/engine-internals/flocks.md).
    constexpr ptrdiff_t kDefaultModel = 0x28;
    constexpr ptrdiff_t kClimbRate = 0x94;
    constexpr uint32_t kFish = FCSE::Crc32("graphics\\characters\\animals\\fish\\river_fish02.xbg");

    void __fastcall FinalizeDetour(uint8_t* boids, void* unused) {
        g_originalFinalize(boids, unused);
        if (*reinterpret_cast<const uint32_t*>(boids + kDefaultModel) == kFish) {
            *reinterpret_cast<float*>(boids + kClimbRate) = 0.0f;
        }
    }
}

namespace WildlifeOverhaul::Shoals {

bool Install() {
    if (!g_finalize) {
        FCSE::Logf("shoals: the flock code was not found in this build");
        return false;
    }
    return HookSite(g_finalize, &FinalizeDetour, g_originalFinalize);
}

}
