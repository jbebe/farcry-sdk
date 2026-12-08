// Guard posts that change sides: the rules, kept on each post's map marker. See README.md.
#pragma once

#include <cstdint>
#include <optional>

namespace OutpostOverhaul::Posts {

void SetResetDays(int days);

// Whether a soldier spawns on the player's side: no value when he guards no post of this world.
std::optional<bool> Spawning(uint64_t soldier);

// A guard finalized, `holder` naming him, on the player's side or not.
void Spawned(uint64_t soldier, void* holder, bool friendly);

// A guard's health went to zero.
void Killed(uint64_t soldier, bool byPlayer);

// Whether a soldier is a live guard, and one of a post on the player's side that the player has not betrayed.
bool IsGuard(uint64_t soldier);
bool IsSpared(uint64_t soldier);

// Whether any garrison of the loaded world is on the player's side.
bool AnySpared();

// Once a frame on the game thread.
void Tick();

}
