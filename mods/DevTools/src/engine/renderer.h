// The game's Direct3D 9 device, as somewhere to draw.
//
// Whether the thread that presents a frame is the one the engine updates on is not assumed either
// way here, so a draw reaches the game by queueing rather than by calling. Why it is Present and not
// EndScene is in docs/docs/engine-internals/presentation-and-input.md.
#pragma once

#include "engine/frame_stats.h"

struct IDirect3DDevice9;

namespace DevTools::Renderer {

// What to draw, called once per frame with the back buffer bound and a scene open.
using DrawFn = void (*)(IDirect3DDevice9* device);

// Called with every frame presented, drawn on or not, before the draw.
using FrameFn = void (*)(const FrameStats::Frame& frame);

// Called before the device is reset, which happens on a resize or an alt-tab. Everything held on
// the device has to go; the next draw builds it again.
using DeviceLostFn = void (*)();

// Adds a frame subscriber, in the order they will be called. Call from FCSE_Load.
void Subscribe(FrameFn fn);

// Adds a draw that runs every frame before the overlay's, whether or not the overlay is open, and
// what to do when the device is reset. Four at most; call from FCSE_Load.
void AddDraw(DrawFn draw, DeviceLostFn onDeviceLost);

// Takes over the engine's Present and Reset. Call once from FCSE_Load. False means the overlay
// cannot draw, which it logs, and nothing that draws is left hooked.
bool Install(DrawFn draw, DeviceLostFn onDeviceLost);

}
