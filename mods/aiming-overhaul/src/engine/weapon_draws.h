// The first-person weapon's draws: its depth, drawn a second time into a texture of our own, the
// pass its colour is drawn in, and each of its draws as it happens.
//
// See docs/docs/engine-internals/presentation-and-input.md for the passes.
#pragma once

#include "engine/frame.h"

#include <d3d9.h>

namespace AimingOverhaul::WeaponDraws {

// The projection the weapon is drawn with.
struct Projection {
    // One over the tangent of half the field of view, up.
    float verticalScale;
    // The two terms of stored depth, depthScale + depthOffset / metres.
    float depthScale;
    float depthOffset;
};

struct Depth {
    // Hardware depth at half the scene's size over the whole depth range, of the gun as the engine
    // draws it, before any listener's changes; one where the weapon is not. Borrowed until
    // ReleaseDeviceObjects.
    IDirect3DTexture9* texture;
    UINT width;
    UINT height;
    Projection projection;
};

// One of the gun's draws: its first index, primitives and vertices, and whether it is of the gun's
// depth rather than its colour.
struct Call {
    UINT startIndex;
    UINT primitiveCount;
    UINT numVertices;
    bool depthPass;
};

using GunPassFn = void (*)(const Frame::Pass& pass, const Depth& depth);
// False drops the draw.
using GunDrawFn = bool (*)(IDirect3DDevice9* device, const Call& call);
using DeviceFn = void (*)(IDirect3DDevice9* device);

struct Listener {
    // As the gun's depth pass begins, before its first draw, so the gun's place is settled before
    // any draw of it, depth or colour.
    DeviceFn beforeDepth;
    // As the gun's colour pass begins, before its first draw, and as it ends.
    DeviceFn beforeColour;
    GunPassFn onGunPass;
    // As each pass with a first-person colour draw in it ends, its glass and reticles among them;
    // the last call of a frame comes after the gun's last draw.
    Frame::PassFn afterGun;
    // Before each of the gun's draws, depth and colour.
    GunDrawFn beforeDraw;
    // As the frame's tone-mapped image is finished in the back buffer, under the interface.
    Frame::CompositeFn onComposite;
};

// Takes over the frame and the engine device's indexed draw, and calls `listener` while the player
// is down the sights or a scope, and for a few frames after a scope, which the render thread can
// still be drawing. False when they cannot be hooked.
bool Install(const Listener& listener);

// Whether anything can be drawn on the gun: the game draws with Direct3D 9, as seen from its first
// frame on, and the device has not refused the gun's depth. From any thread.
bool CanDraw();

// Render thread: whether this frame draws the gun, and so the world, zoomed past the aim's field of
// view while SetWideGun is on, as known from the frame's first gun draw on. A frame drawn behind
// the game's own state, as when the scope has just gone down, answers for itself.
bool ZoomedFrame();

// Render thread: the gun's depth as drawn this frame, which it is only while the sights are up; false
// in a frame without it.
bool GunDepth(Depth& out);

// While on, the gun and arms are drawn at the aim's field of view, whatever the world is zoomed to,
// as a scope whose picture is in its lens wants them; from any thread.
void SetWideGun(bool on);

// Render thread, as the gun's colour pass begins: how far the gun and arms drawn wide are moved, in
// the world, from this draw on, under a zoomed world or on the way up to one.
void SetWideShift(const float shift[3]);

void ReleaseDeviceObjects();

}
