// Shapes drawn into the world itself, inside the frame's sky pass: the last of the world's passes,
// where the scene's depth is complete and the camera the world was drawn with is still bound, so
// they hide behind what stands in front of them. See
// docs/docs/engine-internals/presentation-and-input.md.
#pragma once

#include <cstdint>
#include <vector>

namespace DevTools::WorldDraw {

// A point in world coordinates and its colour as a D3DCOLOR, alpha included.
struct Vertex {
    float x;
    float y;
    float z;
    uint32_t colour;
};

// A disc facing the camera at a point in the world, `pixels` across on screen at any distance.
struct Dot {
    float x;
    float y;
    float z;
    float pixels;
    uint32_t colour;
};

// One frame's shapes: lines as vertex pairs, drawn a few pixels wide facing the camera, and
// translucent triangles as vertex triples, drawn under the lines, with the dots drawn last.
struct Frame {
    std::vector<Vertex> lines;
    std::vector<Vertex> triangles;
    std::vector<Dot> dots;
};

// Fills the frame's shapes. Called on the render thread, once a frame, into a frame every fill
// shares, so it only adds.
using FillFn = void (*)(Frame& out);

// Takes over the engine device's EndScene. Call once from FCSE_Load; logs if it cannot.
void Install();

// Whether `fill` is drawn each frame, four at most. With none, which is how it starts, nothing is
// drawn and every pass costs one test.
void SetFill(FillFn fill, bool on);

}
