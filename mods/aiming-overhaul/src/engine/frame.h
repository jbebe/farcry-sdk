// The engine's frame, followed pass by pass from EndScene.
//
// See docs/docs/engine-internals/presentation-and-input.md for the passes and how they are told
// apart.
#pragma once

#include <cstdint>
#include <d3d9.h>

namespace AimingOverhaul::Frame {

// A frame or pass number nothing has had.
inline constexpr uint32_t kNever = 0xFFFFFFFFu;

// One of the world's passes, as it ends.
struct Pass {
    IDirect3DDevice9* device;
    // The pass's render target, borrowed for the callback.
    IDirect3DSurface9* target;
    uint32_t serial;
};

using PassFn = void (*)(const Pass&);
// With the back buffer, borrowed for the callback.
using CompositeFn = void (*)(IDirect3DDevice9* device, IDirect3DSurface9* frame);

// Takes over the engine device's EndScene; `onScenePass` runs as each of the world's passes ends,
// with its target and depth still bound, and `onComposite` as the frame's tone-mapped image is
// finished in the back buffer, under the interface. False when it cannot be hooked.
bool Install(PassFn onScenePass, CompositeFn onComposite);

// Has `onComposite` run there too, after those already added.
void AddComposite(CompositeFn onComposite);

// How many passes have ended so far, so two draws with the same serial are in the same pass.
uint32_t PassSerial();

// Counts frames, stepping as the composite ends one.
uint32_t Number();

// Whether `frame` is this one or one of the `frames` before it.
inline bool Within(uint32_t frame, uint32_t frames) {
    return frame != kNever && Number() - frame <= frames;
}

// Whether this frame's sky pass has ended, which puts a draw after the whole world.
bool PastSky();

// The world camera the frame's sky pass was drawn with: where it is, which way it looks, its right
// and up as unit vectors in the world, and the projection's scale, one over the tangent of half
// the field of view, across and up.
struct Camera {
    float position[3];
    float direction[3];
    float right[3];
    float up[3];
    float scaleX;
    float scaleY;
    uint32_t frame = kNever;
};

// The camera as the sky pass left it; `frame` is the frame's number, or kNever before one was read.
const Camera& WorldCamera();

// A world point's depth along the camera and its pixel, y down; false nearer than `nearest` metres
// to the camera's plane.
bool Project(const Camera& camera, const float point[3], float pixel[2], float& depth,
             float nearest);

// The back buffer's size as the last pass found it.
UINT Width();
UINT Height();

}
