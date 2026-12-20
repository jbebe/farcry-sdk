// A gun whose iron sight line is not along its bore: the arms and gun turned about the eye down the
// iron sights, so the line lies along the view. `AimingOverhaul.SightPitch` and `AimingOverhaul.SightYaw`
// on the gun's entity data.
#pragma once

#include "body.h"

#include <cstdint>

namespace AimingOverhaul::SightTurn {

// Reads the pitch and yaw of the weapon now in hand, or null. Call each time the weapon or its data
// changes.
void Follow(uint8_t* weapon);

// How far the arms are turned this frame, by the iron-sight weight.
Body::Offset Posed();

}
