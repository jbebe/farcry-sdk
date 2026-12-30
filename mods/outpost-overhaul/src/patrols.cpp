#include "patrols.h"

#include "engine/entity.h"
#include "engine/game.h"
#include "engine/sound.h"
#include "fcse_api.h"
#include "report.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <random>
#include <span>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace {
    // A patrol ghost's entity id and its path's, 0 for a boat's.
    struct FootPath {
        uint64_t ghost;
        uint64_t path;
    };

#include "footpaths_table.inc"

    struct World {
        const char* name;
        // Sorted by ghost.
        std::span<const FootPath> paths;
    };

    const World kWorlds[] = {
        {"world1", kWorld1FootPaths},
        {"world2", kWorld2FootPaths},
        {"testrange", kTestRangeFootPaths},
    };

    constexpr int kFewest = 2;
    constexpr int kMost = 4;
    constexpr const char* kPointPrefix = "STP_archetypes.OutpostOverhaul.Patrol_";

    // What civilians drive, each with its horn's sound event, and the civilians every world's library holds.
    struct Ride {
        const char* vehicle;
        uint32_t horn;
    };
    constexpr uint32_t kCarHorn = 0x00F70000;
    constexpr uint32_t kTruckHorn = 0x00F70003;
    constexpr Ride kRides[] = {
        {"vehicle.Land.JeepWrangler", kCarHorn}, {"vehicle.Land.Datsun", kCarHorn}, {"vehicle.Land.BigTruck", kTruckHorn}};
    constexpr const char* kCivilians[] = {"buddies.Civilians.Male_Civilian",
                                          "buddies.Civilians.Female_Civilian_NoDress"};

    // Metres from the player within which a civilian car honks, and beyond which it may honk again.
    constexpr float kHonkRange = 30.0f;
    constexpr float kHonkAgain = 70.0f;

    // On the player: the civilian riders, "ghost horn entity" entries apart by commas; the most text it takes.
    constexpr const char* kRidersKey = "OutpostOverhaul.Riders";
    constexpr size_t kRidersText = 4096;

    using Clock = std::chrono::steady_clock;
    constexpr auto kCooldown = std::chrono::seconds(120);
    constexpr auto kPoll = std::chrono::seconds(1);
    // Metres from a living walker or a queued car within which no ghost comes out, and how long a queued car
    // whose crew never joins keeps others away.
    constexpr float kClearance = 20.0f;
    constexpr auto kQueuedFor = std::chrono::seconds(30);

    struct QueuedCar {
        float x;
        float y;
        Clock::time_point until;
    };

    // A ghost that came out on foot: its soldiers while one may be alive, then when it may come out again.
    struct Out {
        std::vector<void*> soldiers;
        Clock::time_point until;
    };

    int g_footShare = 50;
    int g_civilianShare = 25;
    std::mt19937 g_random{std::random_device{}()};
    // A ghost out as civilians: its horn, and whether it honked on this pass by the player.
    struct Car {
        uint32_t horn = 0;
        bool honked = false;
    };
    std::unordered_map<uint64_t, Car> g_cars;
    // By entity, the civilian ghost it rides with.
    std::unordered_map<uint64_t, uint64_t> g_riders;
    // Whether the riders changed since the player's list was written, and are to be read from it: after a load.
    bool g_ridersChanged = false;
    bool g_readRiders = true;

    // The seats of a vehicle by the start of its archetype's name, a longer start before a shorter one.
    struct Seats {
        const char* vehicle;
        int count;
    };
    constexpr Seats kSeats[] = {
        {"vehicle.Land.BigTruck", 2},
        {"vehicle.Land.Buggy", 1},
        {"vehicle.Land.Datsun", 2},
        {"vehicle.Land.DLC_Vehicle1_DLC1.Multi", 1},
        {"vehicle.Land.DLC_Vehicle1_DLC1", 2},
        {"vehicle.Land.DLC_Vehicle2_DLC1", 3},
        {"vehicle.Land.JeepLiberty", 4},
        {"vehicle.Land.JeepWrangler", 4},
        {"vehicle.Land.Rover", 3},
        {"vehicle.Sea.FishingBoat", 2},
        {"vehicle.Sea.GunBoat", 4},
        {"vehicle.Sea.SwampBoat", 2},
    };

    int Roll(int low, int high) { return std::uniform_int_distribution<int>(low, high)(g_random); }

    template <class T, size_t N>
    const T& Pick(const T (&from)[N]) {
        return from[Roll(0, static_cast<int>(N) - 1)];
    }

    void Join(uint64_t ghost, uint64_t entity) {
        if (g_riders.emplace(entity, ghost).second) {
            g_ridersChanged = true;
            OutpostOverhaul::Report("patrol %llu civilian %llu", ghost, entity);
        }
    }

    // Adds the riders the player's list holds: those the loaded game brought back.
    void ReadRiders(void* player) {
        char text[kRidersText] = "";
        FCSE::ApiPointer()->EntityData->GetString(player, kRidersKey, text, sizeof(text));
        for (const char* entry = text; *entry != '\0';) {
            char* end = nullptr;
            const uint64_t ghost = std::strtoull(entry, &end, 10);
            const auto horn = static_cast<uint32_t>(std::strtoul(end, &end, 10));
            const uint64_t entity = std::strtoull(end, &end, 10);
            if (ghost == 0 || entity == 0) {
                return;
            }
            g_cars[ghost].horn = horn;
            OutpostOverhaul::Sound::Hold(horn);
            Join(ghost, entity);
            entry = *end == ',' ? end + 1 : end;
        }
    }

    void WriteRiders(void* player) {
        std::string text;
        for (const auto& [entity, ghost] : g_riders) {
            text += (text.empty() ? "" : ",") + std::to_string(ghost) + " " + std::to_string(g_cars[ghost].horn) + " " +
                    std::to_string(entity);
        }
        FCSE::ApiPointer()->EntityData->SetString(player, kRidersKey, text.c_str());
        g_ridersChanged = false;
    }

    // Sounds the car's horn from a rider at `at` when he comes within range of `player`.
    void Honk(uint64_t ghost, const float* at, const float* player) {
        Car& car = g_cars[ghost];
        const float apart = std::hypot(at[0] - player[0], at[1] - player[1]);
        if (apart > kHonkAgain) {
            car.honked = false;
        } else if (apart <= kHonkRange && !car.honked) {
            car.honked = true;
            OutpostOverhaul::Report(OutpostOverhaul::Sound::Play(car.horn, at) ? "patrol %llu honks"
                                                                              : "patrol %llu horn refused",
                                    ghost);
        }
    }

    // Forgets the riders gone from the world, and has each car honk from its first living rider still aboard.
    void Watch(const float* player) {
        std::unordered_set<uint64_t> heard;
        for (auto it = g_riders.begin(); it != g_riders.end();) {
            void* holder = OutpostOverhaul::Entity::Acquire(it->first);
            void* rider = OutpostOverhaul::Entity::Of(holder);
            if (rider == nullptr) {
                g_ridersChanged = true;
                it = g_riders.erase(it);
            } else {
                if (OutpostOverhaul::Entity::Health(rider).value_or(0.0f) > 0.0f &&
                    OutpostOverhaul::Entity::InVehicle(rider) && heard.insert(it->second).second) {
                    Honk(it->second, OutpostOverhaul::Entity::Where(rider), player);
                }
                ++it;
            }
            OutpostOverhaul::Entity::Release(holder);
        }
    }

    std::unordered_map<uint64_t, Out> g_out;
    Clock::time_point g_lastPoll;

    bool Alive(void* holder) {
        void* soldier = OutpostOverhaul::Entity::Of(holder);
        return soldier != nullptr && OutpostOverhaul::Entity::Health(soldier).value_or(1.0f) > 0.0f;
    }

    void Release(Out& out) {
        for (void*& holder : out.soldiers) {
            OutpostOverhaul::Entity::Release(holder);
        }
        out.soldiers.clear();
    }

    // Starts the cooldown once the last of the ghost's soldiers is gone.
    void Poll(uint64_t ghost, Out& out) {
        if (!out.soldiers.empty() && std::none_of(out.soldiers.begin(), out.soldiers.end(), Alive)) {
            Release(out);
            out.until = Clock::now() + kCooldown;
            OutpostOverhaul::Report("patrol %llu walkers gone", ghost);
        }
    }

    std::unordered_map<uint64_t, QueuedCar> g_queued;

    // Whether living walkers, or a car another ghost queued to come out, are within kClearance of `at`.
    bool Crowded(uint64_t asking, const float* at) {
        const auto near = [at](float x, float y) { return std::hypot(x - at[0], y - at[1]) < kClearance; };
        const auto now = Clock::now();
        std::erase_if(g_queued, [now](const auto& queued) { return queued.second.until < now; });
        for (const auto& [ghost, car] : g_queued) {
            if (ghost != asking && near(car.x, car.y)) {
                return true;
            }
        }
        for (const auto& [ghost, out] : g_out) {
            for (void* holder : out.soldiers) {
                const void* soldier = OutpostOverhaul::Entity::Of(holder);
                const float* where = soldier != nullptr ? OutpostOverhaul::Entity::Where(soldier) : nullptr;
                if (where != nullptr && near(where[0], where[1])) {
                    return true;
                }
            }
        }
        return false;
    }

    // The ghost's row in the loaded world's table, or null when it is no patrol's.
    const FootPath* RowOf(uint64_t ghost) {
        const char* name = OutpostOverhaul::Game::WorldName();
        for (const World& world : kWorlds) {
            if (name == nullptr || std::strcmp(name, world.name) != 0) {
                continue;
            }
            const auto it = std::lower_bound(world.paths.begin(), world.paths.end(), ghost,
                                             [](const FootPath& row, uint64_t id) { return row.ghost < id; });
            return it != world.paths.end() && it->ghost == ghost ? &*it : nullptr;
        }
        return nullptr;
    }

    // The path of the ghost's land patrol in the loaded world, or 0.
    uint64_t PathOf(uint64_t ghost) {
        const FootPath* row = RowOf(ghost);
        return row != nullptr ? row->path : 0;
    }
}

namespace OutpostOverhaul::Patrols {

void SetFootShare(int percent) { g_footShare = percent; }

void SetCivilianShare(int percent) { g_civilianShare = percent; }

bool IsPatrol(uint64_t ghost) { return RowOf(ghost) != nullptr; }

int SeatsIn(const char* vehicle) {
    for (const Seats& seats : kSeats) {
        if (std::strncmp(vehicle, seats.vehicle, std::strlen(seats.vehicle)) == 0) {
            return seats.count;
        }
    }
    return 0;
}

std::optional<Walk> OnFoot(uint64_t ghost) {
    const uint64_t path = PathOf(ghost);
    if (path == 0 || Roll(0, 99) >= g_footShare) {
        return std::nullopt;
    }
    return Walk{Roll(kFewest, kMost), path};
}

std::optional<CivilianCar> AsCivilians(uint64_t ghost) {
    if (PathOf(ghost) == 0 || Roll(0, 99) >= g_civilianShare) {
        return std::nullopt;
    }
    const Ride& ride = Pick(kRides);
    return CivilianCar{ride.vehicle, ride.horn, {Pick(kCivilians), Pick(kCivilians)}, Roll(1, 2)};
}

void ComingOut(uint64_t ghost) {
    g_ridersChanged |= std::erase_if(g_riders, [ghost](const auto& rider) { return rider.second == ghost; }) > 0;
    g_cars.erase(ghost);
}

void OutAsCivilians(uint64_t ghost, const CivilianCar& car) {
    g_cars[ghost] = {car.horn};
    Sound::Hold(car.horn);
}

void Grouped(uint64_t ghost, uint64_t entity) {
    g_queued.erase(ghost);
    if (g_cars.contains(ghost)) {
        Join(ghost, entity);
    }
}

bool IsCivilian(uint64_t entity) { return g_riders.contains(entity); }

std::string PointOf(uint64_t path) { return kPointPrefix + std::to_string(path); }

void Queued(uint64_t ghost, const float* at) { g_queued[ghost] = {at[0], at[1], Clock::now() + kQueuedFor}; }

bool MayComeOut(uint64_t ghost, const float* at) {
    if (Game::Loading() || Game::PlayerEntity() == nullptr || Crowded(ghost, at)) {
        return false;
    }
    const auto it = g_out.find(ghost);
    if (it == g_out.end()) {
        return true;
    }
    if (!it->second.soldiers.empty() || Clock::now() < it->second.until) {
        return false;
    }
    g_out.erase(it);
    return true;
}

void CameOut(uint64_t ghost, std::vector<void*> soldiers) { g_out[ghost].soldiers = std::move(soldiers); }

void Tick() {
    // A load replaces the world: what was known of its riders goes, and is read from the loaded player.
    if (Game::Loading()) {
        if (!g_readRiders) {
            g_readRiders = true;
            g_riders.clear();
            g_cars.clear();
        }
        return;
    }
    const auto now = Clock::now();
    if (now - g_lastPoll < kPoll) {
        return;
    }
    g_lastPoll = now;
    for (auto& [ghost, out] : g_out) {
        Poll(ghost, out);
    }
    void* player = Game::PlayerEntity();
    if (player == nullptr) {
        return;
    }
    if (std::exchange(g_readRiders, false)) {
        ReadRiders(player);
    }
    if (!g_riders.empty()) {
        Watch(Entity::Where(player));
    }
    if (g_ridersChanged) {
        WriteRiders(player);
    }
}

}
