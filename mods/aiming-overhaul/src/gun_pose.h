// The gun in hand placed off the camera as it is drawn, from its own draws' constants, which carry
// the engine's fractions of a world position: it holds still far out in a world, where the game
// thread's root and eye, rounded to the world's floats, step by fractions of a millimetre.
// See docs/docs/engine-internals/presentation-and-input.md.
#pragma once

#include <d3d9.h>

namespace AimingOverhaul::GunPose {

// The gun's root off the camera in the world's axes, metres, and the root's axes: x right, y along
// the barrel, z up.
struct Pose {
    float place[3];
    float axes[3][3];
};

// The point `local`, in the root's own axes, off the camera.
inline void ToWorld(const Pose& pose, const float local[3], float world[3]) {
    for (int i = 0; i < 3; i++) {
        world[i] = pose.place[i] + local[0] * pose.axes[0][i] + local[1] * pose.axes[1][i] +
                   local[2] * pose.axes[2][i];
    }
}

// Game thread, as the camera is placed: the gun root's matrix as it was found, or null with no lens
// or holographic sight in hand to place.
void OnCameraPlaced(const float eye[3], const float forward[3], const float* root);

// Game thread: the gun in hand or its parts changed, so where its root lies in them is learned anew.
void Forget();

// Render thread, before each of the gun's colour draws.
void OnColourDraw(IDirect3DDevice9* device, UINT startIndex, UINT primitiveCount, UINT numVertices);

// Render thread, once the gun's colour pass has drawn it: the root as drawn this frame; false before
// where it lies in the gun's parts is known.
bool Drawn(Pose& out);

}
