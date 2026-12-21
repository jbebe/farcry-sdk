// The fire strategy's pointer to its properties, and the copies it is pointed at.
#include "engine/properties.h"

#include "dunia/inventory.h"
#include "dunia/sound.h"
#include "engine/sound.h"
#include "fcse_api.h"

#include <malloc.h>

#include <cstring>
#include <map>
#include <set>
#include <tuple>

namespace {
    namespace Props = Dunia::CWeaponFireBulletProperties;
    namespace Repository = Dunia::CWeaponsPropertiesRepository;
    using Dunia::Field;

    // A copy is made once for the shared object it copies, the burst length and the donor, and kept
    // for the session: the strategy never frees what it reads, and a copy's pointers are the shared
    // object's own.
    std::map<std::tuple<const uint8_t*, int, const char*>, uint8_t*> g_copies;
    std::map<const uint8_t*, const uint8_t*> g_originals;
    std::set<const char*> g_missing;

    // The last request and what it left: the strategy, the pointer written to it, the burst and the
    // donor, so that an unchanged frame returns at once.
    const uint8_t* g_lastStrategy = nullptr;
    const uint8_t* g_lastPointer = nullptr;
    int g_lastBurst = -1;
    const char* g_lastDonor = nullptr;

    // Every sound field but the empty click, which stays the gun's own.
    struct Run {
        ptrdiff_t begin;
        ptrdiff_t end;
    };
    constexpr Run kRuns[] = {{Props::kSingleSound, Props::kEmptySound}, {Props::kThirdSingleSound, Props::kSoundsEnd}};

    // The sound ids among them, whose banks are kept loaded.
    constexpr ptrdiff_t kIds[] = {Props::kSingleSound,      Props::kStartSound,      Props::kStopSound,
                                  Props::kThirdSingleSound, Props::kThirdStartSound, Props::kThirdStopSound,
                                  Props::kSingleEchoSound,  Props::kStartEchoSound,  Props::kStopEchoSound};

    // The fire properties of the archetype `name`, loaded if no gun of it has been; null when the game
    // has none.
    const uint8_t* DonorProperties(const char* name) {
        const uint8_t* properties = Repository::Load(name);
        return properties != nullptr ? Field<const uint8_t*>(properties, Dunia::CWeaponProperties::kFireStrategyProperties)
                                     : nullptr;
    }

    void Remember(const uint8_t* strategy, const uint8_t* pointer, int burst, const char* donor) {
        g_lastStrategy = strategy;
        g_lastPointer = pointer;
        g_lastBurst = burst;
        g_lastDonor = donor;
    }

    void Fill(uint8_t* copy, int burst, const uint8_t* donor) {
        Field<uint32_t>(copy, Props::kBurstLength) = static_cast<uint32_t>(burst);
        if (donor == nullptr) {
            return;
        }
        for (const Run& run : kRuns) {
            std::memcpy(copy + run.begin, donor + run.begin, static_cast<size_t>(run.end - run.begin));
        }
        // The donor's own muzzle stims, so soldiers hear the shot only as far as the donor's.
        Field<const void*>(copy, Props::kMuzzleStims) = Field<const void*>(donor, Props::kMuzzleStims);
        Field<uint32_t>(copy, Props::kMuzzleStimsCount) = Field<uint32_t>(donor, Props::kMuzzleStimsCount);
        for (const ptrdiff_t id : kIds) {
            WeaponCustomization::Sound::Hold(Field<uint32_t>(copy, id));
        }
    }
}

namespace WeaponCustomization::Properties {

void Use(void* weapon, int burst, const char* donor) {
    const auto* impl = Field<const uint8_t*>(weapon, Dunia::CWeapon::kImplementation);
    const auto* strategy = impl != nullptr ? Field<uint8_t*>(impl, Dunia::SWeaponImpl::kFireStrategy) : nullptr;
    if (strategy == nullptr) {
        return;
    }
    auto& pointer = Field<const uint8_t*>(strategy, Dunia::CWeaponFireBulletStrategy::kProperties);
    if (strategy == g_lastStrategy && pointer == g_lastPointer && burst == g_lastBurst && donor == g_lastDonor) {
        return;
    }
    const auto copied = g_originals.find(pointer);
    const uint8_t* shared = copied != g_originals.end() ? copied->second : pointer;
    if (shared == nullptr) {
        return;
    }
    const char* requested = donor;
    if (donor != nullptr && g_missing.contains(donor)) {
        donor = nullptr;
    }
    const uint8_t* source = nullptr;
    if (donor != nullptr && !g_copies.contains({shared, burst, donor})) {
        source = DonorProperties(donor);
        if (source == nullptr) {
            FCSE::Logf("suppressor: the sounds of %s could not be found - a suppressed gun keeps its own", donor);
            g_missing.insert(donor);
            donor = nullptr;
        }
    }
    if (donor == nullptr && burst == static_cast<int>(Field<uint32_t>(shared, Props::kBurstLength))) {
        Remember(strategy, pointer = shared, burst, requested);
        return;
    }
    uint8_t*& copy = g_copies[{shared, burst, donor}];
    if (copy == nullptr) {
        copy = static_cast<uint8_t*>(_aligned_malloc(Props::kSize, 16));
        std::memcpy(copy, shared, Props::kSize);
        Fill(copy, burst, source);
        g_originals[copy] = shared;
    }
    Remember(strategy, pointer = copy, burst, requested);
}

}
