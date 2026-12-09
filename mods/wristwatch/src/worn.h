// The watch worn on the left forearm, whose hands show the game's clock.
#pragma once

#include <cstdint>

namespace Wristwatch::Worn {

// False, and logged, when this build lacks what the worn watch needs.
bool Install();

// Spawns, binds and sets the watch's hands for the player's pawn, or null; called every frame after Raise::Tick.
void Tick(float seconds, uint8_t* pawn);

// Lets go of the watch with no engine call, as its world is unloaded.
void Forget();

}
