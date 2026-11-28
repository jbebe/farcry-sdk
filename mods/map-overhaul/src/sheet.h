// The sheet as render_map.py draws it and sheet.py cuts it: the world from 660 to 4460 m each way at 1:3 600,
// its middle the root's, in 3x3 flat panels, each in the frame of its hinge bone on its edge toward the middle.
#pragma once

#include "fcse_api.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace MapOverhaul::Sheet {

inline constexpr float kMiddle = 2560.0f;
inline constexpr float kScale = 3600.0f;
inline constexpr float kSize = 3800.0f / kScale;
inline constexpr float kPanel = kSize / 3.0f;
// Each panel's bone by its index: the row from the bottom times three, plus the column from the left.
inline constexpr uint32_t kPanels[9] = {
    FCSE::Crc32("PanelBL"), FCSE::Crc32("PanelB"), FCSE::Crc32("PanelBR"),
    FCSE::Crc32("PanelL"),  FCSE::Crc32("PanelC"), FCSE::Crc32("PanelR"),
    FCSE::Crc32("PanelTL"), FCSE::Crc32("PanelT"), FCSE::Crc32("PanelTR"),
};

// The panel whose outer corner hangs back under its own weight, the top right; how far back its tip hangs and
// how far in from it the paper curls, metres, as sheet.py curls the mesh.
inline constexpr uint32_t kHangingPanel = 8;
inline constexpr float kHangDepth = 0.04f;
inline constexpr float kHangLength = 0.14f;

// How far behind its plane the hanging panel's paper lies at (x, y) in its hinge's frame, where the panel runs
// from 0 to kPanel each way: back as the square of how far past the curl's line, across the corner, it is.
inline float Hang(float x, float y) {
    const float past = std::max(0.0f, (x + y - (2.0f * kPanel - kHangLength)) / kHangLength);
    return -kHangDepth * past * past;
}

// Where a world position lies on the sheet, in metres from its middle, clamped onto it, and whether it was off
// it; and the panel it lies on, by its column and row, -1 to 1.
struct Spot {
    float x, y;
    bool outside;
    int column, row;

    uint32_t Panel() const {
        return static_cast<uint32_t>((row + 1) * 3 + column + 1);
    }
};

inline Spot SpotOf(const float* at) {
    const float half = kSize / 2.0f, fold = kPanel / 2.0f;
    Spot spot{(at[0] - kMiddle) / kScale, (at[1] - kMiddle) / kScale, false, 0, 0};
    spot.outside = std::fabs(spot.x) > half || std::fabs(spot.y) > half;
    spot.x = std::clamp(spot.x, -half, half);
    spot.y = std::clamp(spot.y, -half, half);
    spot.column = spot.x < -fold ? -1 : spot.x > fold ? 1 : 0;
    spot.row = spot.y < -fold ? -1 : spot.y > fold ? 1 : 0;
    return spot;
}

}
