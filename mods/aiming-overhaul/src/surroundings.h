// The world around a scope's lens at the field of view the eye has without one, as with both eyes
// open: a second, cheaper view laid down outside the lens, with the zoomed view inside it.
#pragma once

#include <d3d9.h>

namespace AimingOverhaul::Surroundings {

// For SecondView: the field of view to draw the second view at this frame, or nought.
float Want(float cameraFov);

// At the gun's first depth draw, before the world is drawn: hides the zoomed world from its passes
// outside the lens, once a frame.
void OnGunDepth(IDirect3DDevice9* device);

// Lays the second view down outside the lens, as the gun's colour pass begins, under the gun.
void BeforeColour(IDirect3DDevice9* device);

void ReleaseDeviceObjects();

// After a world unload: the second view is drawn once in the first frame of the world loaded next.
void Rewarm();

}
