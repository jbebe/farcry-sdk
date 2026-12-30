// Land patrols that come out on foot, walking their path instead of driving it. See README.md.
#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace OutpostOverhaul::Patrols {

// How far apart the walkers stand, in metres.
inline constexpr float kSpacing = 1.5f;

// A patrol's soldiers, in turn: of the faction the game puts the guard posts and the convoys in.
inline constexpr std::array kSoldiers = {"enemy_archetypes.Blue_Faction.Assault_Caucasian",
                                         "enemy_archetypes.Blue_Faction.Assault_Nubian"};

struct Walk {
    // How many soldiers, each of kSoldiers in turn, wrapping.
    int soldiers;
    // The patrol's path.
    uint64_t path;
};

struct CivilianCar {
    // The vehicle's archetype and its horn's sound event, the archetypes of the people in it, the driver
    // first, and how many of them ride.
    const char* vehicle;
    uint32_t horn;
    std::array<const char*, 2> people;
    int count;
};

// The smart-terrain point archetype that walks its taker along `path`, one per soldier.
std::string PointOf(uint64_t path);

void SetFootShare(int percent);
void SetCivilianShare(int percent);

// Whether a ghost is a patrol's, not a convoy's or a mission's.
bool IsPatrol(uint64_t ghost);

// The seats of a vehicle's archetype, at most kMostSeats, or 0 for one that is not known.
inline constexpr int kMostSeats = 4;
int SeatsIn(const char* vehicle);

// The walk a ghost's patrol takes instead of its car, or nothing when it drives: rolled anew each call.
std::optional<Walk> OnFoot(uint64_t ghost);

// The civilians a land patrol that drives comes out as instead of its soldiers, or nothing: rolled anew each call.
std::optional<CivilianCar> AsCivilians(uint64_t ghost);

// A ghost is about to come out anew, whatever as: what rode with it as civilians is forgotten.
void ComingOut(uint64_t ghost);

// A ghost queued to come out as civilians in `car`, and an entity the engine put in a ghost's group.
void OutAsCivilians(uint64_t ghost, const CivilianCar& car);
void Grouped(uint64_t ghost, uint64_t entity);

// Whether an entity rides with a patrol that is out as civilians.
bool IsCivilian(uint64_t entity);

// A ghost that came out on foot stays a ghost for the engine. These keep it from coming out again
// while one of its soldiers is alive, and for a cooldown after the last is gone, and keep any ghost
// from coming out at `at` within reach of walkers or of a car queued to come out, where one would
// land on the other.
bool MayComeOut(uint64_t ghost, const float* at);

// A ghost the engine queued to come out by car at `at`, which it spawns later; its crew joining its
// group says the car is out.
void Queued(uint64_t ghost, const float* at);

// The soldiers a ghost came out with, as holders whose reference passes to the patrol.
void CameOut(uint64_t ghost, std::vector<void*> soldiers);

// Once a frame on the game thread: notices a ghost's soldiers gone and starts its cooldown, keeps the list
// of civilian riders on the player, who is saved, so a load brings them back, and has a civilian car that
// comes near the player sound its horn.
void Tick();

}
