// Skipping time from the raised watch away from any bed, by running the day's clock fast.
#pragma once

#include <cstdint>

namespace Wristwatch::Skip {

// False, and logged, when this build lacks what the skip needs.
bool Install();

// Whether the next raise may put the dial in the hand: the setting, an unlocked safehouse and no merc alerted nearby.
bool DialAllowed(uint8_t* pawn);

// Once a frame, after Worn::Tick, with the player's pawn or null: takes the dial's confirm, runs the skip and ends it.
void Tick(float seconds, uint8_t* pawn);

// Ends a running skip with no lowering, as its world is unloaded.
void Forget();

bool Running();

}
