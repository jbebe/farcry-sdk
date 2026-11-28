// The compass in the right hand: the game's GPS, given the multiplayer compass's model by the layer. On foot the
// game puts it in the hand with the map, and the map's animation hangs it there; in a vehicle the plugin does,
// when R has the right hand hold it instead of the map. Each time its skeleton is posed it is seated in the
// palm where the GPS's screen was, its needle holding north, swinging a little past it as the player turns, and
// all of it hidden while it is not to show. See docs/docs/design/map.md.
#pragma once

#include <cstdint>

namespace MapOverhaul::Compass {

bool Install();

// Once a frame on the game thread, from the map's update: the map's strategy, whether the compass is to show, the
// player's heading, radians clockwise from north, which the card swings after, and the frame's seconds.
void Update(uint8_t* strategy, bool shown, float heading, float seconds);

// In a vehicle, where the game leaves it in the pocket: the compass shown in the pawn's right hand, equipped and
// bound there the first time; hidden there; and given back to the game, unequipped from the pawn, none when it is
// gone.
void Take(uint8_t* strategy, uint8_t* pawn);
void Put(uint8_t* strategy);
void Release(uint8_t* strategy, uint8_t* pawn);

// The needle's frame in the right hand while the plugin holds the compass there, unturned, 4x4 rows.
void NeedleInHand(float* out);

// Once a skeleton is posed, on any thread.
void Pose(uint8_t* skeleton);

}
