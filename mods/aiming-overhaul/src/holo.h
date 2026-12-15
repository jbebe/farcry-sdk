// A holographic sight fitted to the gun, seen through: no eyepiece, the gun stays drawn, and its lit
// reticle sits on the view's direction at infinity, where a first-person shot goes, seen only
// through the sight's window.
#pragma once

#include "scopes.h"

#include <d3d9.h>

namespace AimingOverhaul::Holo {

// Once a frame, as the camera is placed: puts the window's corners in the world from the gun's root
// node and hands them to the render thread with the camera they belong to.
void OnCameraPlaced(const float eye[3], const float forward[3]);

// Lays the reticle over the finished frame, inside the window.
void OnComposite(IDirect3DDevice9* device, IDirect3DSurface9* frame);

void ReleaseDeviceObjects();

}
