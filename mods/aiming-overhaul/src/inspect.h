// The gun raised and turned across the view for a look while Weapon Customization's selector is
// open: its left side and top toward the eye. While it is up or coming down the gun neither fires
// nor aims, and the game's own idle animation is held off.
#pragma once

#include "body.h"

namespace AimingOverhaul::Inspect {

// Weapon Customization says the selector opened or closed, from any thread.
void SetOpen(bool open);

// Once a frame, with whether a gun of the player's own is in the hands; without one the gun is down at once.
void Update(float seconds, bool carried);

// How far the arms hold the gun posed this frame.
Body::Offset Posed();

// Whether the pose is up or coming down, refusing shots and sights.
bool Blocked();

}
