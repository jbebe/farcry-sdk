// The gun in hand placed off the camera as it is drawn, from the bindings the engine hangs it and the
// camera from: the gun's root is its skeleton's first node on the gun's binding, and both bindings
// are placed in the same posing, so their difference is exact where a world position is rounded to
// the world's floats. See docs/docs/engine-internals/first-person-aiming.md#the-gun-as-drawn.
#pragma once

#include <cstdint>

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

// Game thread, as the engine places an entity from the bone it hangs from: its binding and the
// matrix it was given, which is the bone's, in a frame shared by every child of the same body.
void OnPlaced(const uint8_t* child, const float* placed);

// Game thread, as the camera is placed at `eye` looking along `forward`: the gun's pose off it from
// the bindings as last placed; with `wanted` false, none is kept.
void OnCameraPlaced(const float eye[3], const float forward[3], bool wanted);

// Game thread: the gun in hand changed or was freed, so its skeleton is looked up anew.
void Forget();

// Render thread, once the gun's colour pass has drawn it: the root as placed for the camera of this
// frame; false where it was not found.
bool Drawn(Pose& out);

}
