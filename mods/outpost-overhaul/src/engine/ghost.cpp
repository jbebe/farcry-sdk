#include "engine/ghost.h"

#include "engine/entity.h"
#include "engine/memory.h"
#include "fcse_api.h"
#include "patrols.h"
#include "report.h"

#include <algorithm>
#include <array>
#include <string>
#include <vector>

namespace {
    using namespace OutpostOverhaul;

    // CryVector<String>: the capacity sits above the low six bits of its last field.
    struct Passengers {
        const EngineString* data;
        int32_t count;
        uint32_t capacityAndFlags;
    };
    constexpr int kCapacityShift = 6;

    // A crew of `count` out of `people`, its flags taken from the ghost's own list.
    Passengers CrewOf(const EngineString* people, int count, const Passengers& own) {
        return {people, count, static_cast<uint32_t>(count) << kCapacityShift | (own.capacityAndFlags & 1)};
    }

    // CreateGhostScenario: __thiscall with seven stack arguments, RET 0x1C, AL 1 when queued.
    // IsPositionFarEnoughFromPlayer: __thiscall with the position, RET 4. AddAllToGroup: __thiscall
    // with the group's id and a holder it takes its own reference on, RET 0xC.
    using CreateGhostScenarioFn = bool(__fastcall*)(void* system, void* unused, uint32_t path, const float* position,
                                                    const void* rotation, const uint64_t* ghost,
                                                    const EngineString* vehicle, const Passengers* passengers,
                                                    bool flag);
    using FarEnoughFn = bool(__fastcall*)(void* system, void* unused, const float* position);
    using AddAllToGroupFn = void(__fastcall*)(void* manager, void* unused, uint32_t groupLow, uint32_t groupHigh,
                                              void* const* holder);

    FCSE::Relocation<CreateGhostScenarioFn> g_createGhostScenario{FCSE::Uplay(0x0092DD10)};
    FCSE::Relocation<FarEnoughFn> g_farEnough{FCSE::Uplay(0x009292D0)};
    FCSE::Relocation<void* const*> g_ghostManager{FCSE::Uplay(0x01645D98)};
    FCSE::Relocation<AddAllToGroupFn> g_addAllToGroup{FCSE::Uplay(0x00542EB0)};
    CreateGhostScenarioFn g_originalCreateGhostScenario = nullptr;
    AddAllToGroupFn g_originalAddAllToGroup = nullptr;

    void __fastcall AddAllToGroupDetour(void* manager, void* unused, uint32_t groupLow, uint32_t groupHigh,
                                        void* const* holder) {
        if (const void* entity = Entity::Of(*holder)) {
            Patrols::Grouped(groupLow | static_cast<uint64_t>(groupHigh) << 32, Entity::Id(entity));
        }
        g_originalAddAllToGroup(manager, unused, groupLow, groupHigh, holder);
    }

    // Spawns the walk's soldiers in a row along the world's x, each with a point where he stands, groups them under the
    // ghost, a soldier first, and hands the soldiers to the patrol; on a failed spawn removes what it spawned. False
    // when it failed.
    bool SpawnWalkers(const Patrols::Walk& walk, const uint32_t* layer, const float* position, const void* rotation,
                      uint64_t ghost) {
        const std::string point = Patrols::PointOf(walk.path);
        std::vector<void*> spawned;
        bool ok = true;
        for (int i = 0; i < walk.soldiers && ok; ++i) {
            const float x = position[0] + (i - (walk.soldiers - 1) / 2.0f) * Patrols::kSpacing;
            for (const char* name : {Patrols::kSoldiers[i % Patrols::kSoldiers.size()], point.c_str()}) {
                void* holder = Entity::Spawn(name, layer);
                ok = holder != nullptr;
                if (!ok) {
                    break;
                }
                Entity::Place(Entity::Of(holder), x, position[1], position[2], rotation);
                spawned.push_back(holder);
            }
        }
        if (!ok) {
            for (void*& holder : spawned) {
                Entity::Remove(Entity::Id(Entity::Of(holder)));
                Entity::Release(holder);
            }
            return false;
        }
        std::vector<void*> soldiers;
        for (size_t i = 0; i < spawned.size(); ++i) {
            void*& holder = spawned[i];
            g_originalAddAllToGroup(*g_ghostManager.get(), nullptr, static_cast<uint32_t>(ghost),
                                    static_cast<uint32_t>(ghost >> 32), &holder);
            Report("patrol %llu member %llu", ghost, Entity::Id(Entity::Of(holder)));
            // Soldiers and points alternate, a soldier first.
            if (i % 2 == 0) {
                soldiers.push_back(holder);
            } else {
                Entity::Release(holder);
            }
        }
        Patrols::CameOut(ghost, std::move(soldiers));
        return true;
    }

    // The engine copies the vehicle and the crew out of the call.
    bool __fastcall CreateGhostScenarioDetour(void* system, void* unused, uint32_t path, const float* position,
                                              const void* rotation, const uint64_t* ghost, const EngineString* vehicle,
                                              const Passengers* passengers, bool flag) {
        if (!Patrols::MayComeOut(*ghost, position)) {
            return false;
        }
        Patrols::ComingOut(*ghost);
        // More men than seats crash the game, and mods that change a patrol's car or crew add up to that.
        const int seats = Patrols::SeatsIn(vehicle->Text());
        std::array<EngineString, Patrols::kMostSeats> soldiers;
        Passengers crew = *passengers;
        if (seats > 0 && Patrols::IsPatrol(*ghost)) {
            for (int i = 0; i < seats; ++i) {
                soldiers[i] = EngineString::Of(Patrols::kSoldiers[i % Patrols::kSoldiers.size()]);
            }
            crew = CrewOf(soldiers.data(), seats, *passengers);
        } else if (seats > 0) {
            crew.count = std::min(crew.count, seats);
        }
        const std::optional<Patrols::Walk> walk = crew.count > 0 ? Patrols::OnFoot(*ghost) : std::nullopt;
        if (!walk) {
            const std::optional<Patrols::CivilianCar> car =
                crew.count > 0 ? Patrols::AsCivilians(*ghost) : std::nullopt;
            bool queued = false;
            if (!car) {
                queued = g_originalCreateGhostScenario(system, unused, path, position, rotation, ghost, vehicle, &crew,
                                                       flag);
            } else {
                const EngineString name = EngineString::Of(car->vehicle);
                const EngineString people[] = {EngineString::Of(car->people[0]), EngineString::Of(car->people[1])};
                const Passengers civilians = CrewOf(people, car->count, *passengers);
                queued = g_originalCreateGhostScenario(system, unused, path, position, rotation, ghost, &name,
                                                       &civilians, flag);
                if (queued) {
                    Patrols::OutAsCivilians(*ghost, *car);
                    Report("patrol %llu civilians, %d in %s", *ghost, car->count, car->vehicle);
                }
            }
            if (queued) {
                Patrols::Queued(*ghost, position);
                Report("patrol %llu queued at %.0f %.0f, %d men for %s", *ghost, position[0], position[1], crew.count,
                       vehicle->Text());
            }
            return queued;
        }
        if (!g_farEnough(system, nullptr, position) ||
            !SpawnWalkers(*walk, &path, position, rotation, *ghost)) {
            return false;
        }
        Report("patrol %llu on foot, %d men at %.0f %.0f", *ghost, walk->soldiers, position[0], position[1]);
        // Not queued, so the caller keeps the ghost ghosted: the walkers are not saved, the ghost is.
        return false;
    }
}

namespace OutpostOverhaul::Ghost {

bool Install() {
    if (!g_farEnough || !g_ghostManager || !Hook(g_addAllToGroup, &AddAllToGroupDetour, &g_originalAddAllToGroup) ||
        !Hook(g_createGhostScenario, &CreateGhostScenarioDetour, &g_originalCreateGhostScenario)) {
        FCSE::ApiPointer()->Log("ghost: turning a ghost patrol into a real one was not found in this build");
        return false;
    }
    return true;
}

}
