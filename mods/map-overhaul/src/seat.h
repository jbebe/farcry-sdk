// The folded sheet in a vehicle: held behind the steering wheel toward the chest, read by looking down at it, the
// right hand on it. Taken out, it swings up from beside the thigh turning with the hand; held, the hand drifts
// and lags the seat's jolts. The game seats the body with an animation of its own, so all of it is worked out
// from the posed skeleton each frame rather than kept in the map's banks. Frames are 4x4 rows: the x, y and z
// axes, then the place, in the body's frame (x right, y ahead, z up).
#pragma once

#include <cstdint>

namespace MapOverhaul::Seat {

// The body's bones the seat is worked out from, found in its skeleton; false if one is missing.
bool Find(uint8_t* body);

// Once a frame on the game thread: the seat's frame in the world, the pawn's, while the map is out in a vehicle,
// else null; the steering wheel's frame in the world, null in a car without one; and the frame's seconds.
void Ride(const float* seat, const float* wheel, float seconds);

// Where the folded sheet's root is held, as far out of its stowed place beside the thigh as `out`, 0 to 1.
void Sheet(uint8_t* body, float out, float* sheet);

// The sheet's root in the frame of the view's bone, which a vehicle hangs the map from.
void InView(uint8_t* body, const float* sheet, float* root);

// The right arm bent to hold the sheet's right edge, or the compass with its dial where the sheet would be, as far
// out as `taken` times `swap`, each as `out` for Sheet: `taken` the way the sheet comes out of its stowed place,
// over whose first third the hand leaves the game's own pose for it, `swap` R's way down and up again, which the
// hand makes all on its own.
void Hold(uint8_t* body, float taken, float swap, bool compass);

}
