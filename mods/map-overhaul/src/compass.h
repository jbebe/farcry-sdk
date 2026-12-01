// The compass in the hand: the game's GPS, given the multiplayer compass's model by the layer. On foot the game
// puts it in the right hand with the map, and the map's animation hangs it there; in a vehicle the plugin does,
// when R has the hand that holds the map hold it instead. Each time its skeleton is posed it is seated in the
// palm where the GPS's screen was, its needle holding north, swinging a little past it as the player turns, and
// all of it hidden while it is not to show. See docs/docs/design/map.md.
#pragma once

#include <cstdint>

namespace MapOverhaul::Compass {

bool Install();

// Once a frame on the game thread, from the map's update: the map's strategy, whether the compass is to show, the
// player's heading, radians clockwise from north, which the card swings after, and the frame's seconds.
void Update(uint8_t* strategy, bool shown, float heading, float seconds);

// In a vehicle, where the game leaves it in the pocket: the compass shown in the pawn's right hand, or its left,
// equipped and bound there the first time, moved when the hand changes; hidden there; and given back to the game,
// unequipped from the pawn, none when it is gone.
void Take(uint8_t* strategy, uint8_t* pawn, bool left);
void Put(uint8_t* strategy);
void Release(uint8_t* strategy, uint8_t* pawn);

// In a vehicle, where the compass shows only in the hand the plugin put it in: one showing that the plugin did not
// put there, as a save made with it out leaves it equipped, given back to the game.
void GiveBackStray(uint8_t* strategy, uint8_t* pawn);

// As the world unloads: lets go of the compass's skeleton and of the hand it was put in, which go with the world.
void Forget();

// The needle's frame in the right hand while the plugin holds the compass there, unturned, 4x4 rows.
void NeedleInHand(float* out);

// The compass's root in the hand the plugin binds it to, the left or the right, 4x4 rows; its z axis is the dial's.
const float* RootInHand(bool left);

// Once a skeleton is posed, on any thread.
void Pose(uint8_t* skeleton);

}
