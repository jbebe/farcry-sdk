// Every gun held as near the eye as suits it: at the hip and down the iron sights the gun and arms
// moved back along the view as far as the weapon's tuning brings the eye forward, eased from one to
// the other as the sights come up, while the eye stays where the game puts it.
#pragma once

#include "body.h"

namespace AimingOverhaul::Place {

// Game thread, once a frame, before the body follows. The gun moves only while `carried`.
void Update(float seconds, bool carried);

// How far the arms and the gun are moved this frame.
Body::Offset Posed();

void SetEnabled(bool enabled);

}
