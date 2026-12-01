// The map's two formats: folded down to the fold panel the player is in, as it comes out, and open in full;
// R puts the map away and takes it out in the other one, folding again to where the player is then, by the
// signals the map key's toggle sends the pawn's state machine. Folded, the nine panels are stacked
// into one panel's square at the sheet's root, the player's on top, and the arms take the folded banks, MOVE's
// set 45 beside the map's 9. A bank that carries the sheet lowered says so on the sheet's Format bone, and the
// sheet is stacked for it whichever the format. In a vehicle the sheet is folded only and held over the right
// knee in the right hand (seat.h), the arms keep the map's own set, and R puts it away and takes it out with the
// right hand holding the compass in its place (compass.h), and back, folded again to where the player is. See
// docs/docs/design/map.md.
#pragma once

#include <cstdint>

namespace MapOverhaul::Fold {

bool Install();

// Once a frame on the game thread, from the map's update: the map's strategy, the pawn holding it or null,
// whether the monocular is up, which has an arm set of its own, and the frame's seconds.
void Update(uint8_t* strategy, uint8_t* pawn, bool monocular, float seconds);

// As the world unloads: the map counts as away, lets go of the map's skeleton and the body's, which go with the
// world, and of an R under way, so the loaded game neither takes the map out by itself nor hears the receiver.
void Forget();

// R pressed, from the signal listener: whether the map is out, and so took it.
bool Toggle();

// Whether the map is out, with it the compass and the monocular, which come up only from it; also while R puts it
// away to take it out again.
bool Out();

// Whether the pawn holding the map sits in a vehicle.
bool InVehicle();

// Whether the map is out folded on foot and held up to read, not carried lowered, as the last pose had it.
bool Reading();

// While the open sheet is out on foot: the right hand's frame in the left's, holding the right edge as the left
// holds the left one, mirrored across the sheet as its columns lie in the last pose, 4x4 rows; false otherwise.
bool Across(float* out);

// Once a skeleton is posed, on any thread: stacks the map's panels while it is folded, and in a vehicle sets
// the sheet over the knee and, while the map is out, the right hand on it.
void Pose(uint8_t* skeleton);

// Whether a panel lies under the fold, so its icons are not shown.
bool Hidden(uint32_t panel);

}
