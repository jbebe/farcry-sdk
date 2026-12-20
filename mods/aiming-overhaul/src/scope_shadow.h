// The scope's optics: where the eye's pupil meets the scope's exit pupil, and the dark where it does not.
// Draws over the lens's ocular. See src/scope_shadow.cpp.
#pragma once

#include "engine/frame.h"

namespace AimingOverhaul::ScopeShadow {

// Draws over the scope's ocular as the gun's last pass ends, before the bloom reads the frame.
void OnGunPass(const Frame::Pass& pass);

void SetEnabled(bool enabled);

// Frees everything held on the device. Call before the device is reset.
void ReleaseDeviceObjects();

}
