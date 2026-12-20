// A laser pointer fitted to the gun in hand (Weapon Customization sets AimingOverhaul.Laser and the
// emitter's place on the gun): a red spot of the engine's own light along the barrel, on the first
// thing in its way, with a glare where the barrel's ray lands, washed out by bright surroundings and
// fading with distance; a very faint beam; and shots that leave along the barrel.
#pragma once

#include <d3d9.h>

#include <cstdint>

namespace AimingOverhaul::Laser {

// Finds the engine's scene lights; logs where it cannot, and the dot then lights nothing.
void Install();

// As the world unloads: the dot's light belongs to the world it was made in.
void Forget();

// Reads the laser the weapon in hand carries, each time the weapon or its data changes; null for none.
void Follow(uint8_t* weapon);

// The world matrix, sixteen floats with the axes as rows, of the weapon in hand's root, the
// skeleton's node 0, the gun's model space, read once per camera placement; false where it cannot be
// read. Valid after OnCameraPlaced has run this frame, on the game thread.
bool PlacedFrame(float m[16]);

// Once a frame: whether a gun of the player's own is in the hands.
void SetCarried(bool carried);
bool Carried();

// Once a frame, as the camera is placed: finds where the barrel's ray ends and hands it to the render
// thread with the camera it belongs to.
void OnCameraPlaced(const float eye[3], const float forward[3]);

// Moves a first-person shot the bullet strategy `strategy` sets up to go along the barrel, with the
// spread the game gave it: from the muzzle for the laser, from the eye's point on the axis down a lens
// scope; false, and nothing moved, where neither the laser is on its gun nor a lens scope is up. `look` is the unit direction the game's shot starts
// from, before its spread.
bool MoveShot(uint8_t* strategy, const float look[3], float origin[3], float direction[3]);

// Over the finished frame: the dot, and the beam.
void OnComposite(IDirect3DDevice9* device, IDirect3DSurface9* frame);

void ReleaseDeviceObjects();

}
