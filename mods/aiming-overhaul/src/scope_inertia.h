// A scope held to the eye as the gun's arms hold it still, but for its own sway: it lags the look's
// turn and the body's acceleration on a critically damped spring, and as its picture comes up it
// starts a little below the eye and rises, so the picture opens from one side.
#pragma once

#include "body.h"

#include <cstdint>

namespace AimingOverhaul::ScopeInertia {

// Game thread, once a frame, before the body follows.
void Update(float seconds);

// How far the scope points off the view this frame, up and left, in radians: only its lag.
void Angles(float& pitch, float& yaw);

// Turns the unit `direction` by those angles.
void Turn(float direction[3]);

// How far the arms and gun are moved this frame, outside the stillness the scope is held to.
Body::Offset Posed();

}
