// The scope's shadow: its dark tube until the eye settles behind the lens, and the dark crescent that
// comes in from the lens's rim as the look turns and the eye strays.
#pragma once

#include "engine/frame.h"

namespace AimingOverhaul::ScopeShadow {

// Draws over the scope's ocular as the gun's last pass ends, before the bloom reads the frame.
void OnGunPass(const Frame::Pass& pass);

void SetEnabled(bool enabled);

// Frees everything held on the device. Call before the device is reset.
void ReleaseDeviceObjects();

}
