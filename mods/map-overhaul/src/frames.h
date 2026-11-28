// Frames as 4x4 rows: the x, y and z axes, then the place, a point going from a frame's own space into its
// parent's as v * frame.
#pragma once

namespace MapOverhaul::Frames {

// Frame a, then frame b, each in 4x4 rows: a given in b's space, into b's parent's.
inline void Then(const float* a, const float* b, float* out) {
    for (int r = 0; r < 4; ++r) {
        const float place = r == 3 ? 1.0f : 0.0f;
        for (int c = 0; c < 3; ++c) {
            out[r * 4 + c] = a[r * 4] * b[c] + a[r * 4 + 1] * b[4 + c] + a[r * 4 + 2] * b[8 + c] + place * b[12 + c];
        }
        out[r * 4 + 3] = place;
    }
}

inline void Inverse(const float* frame, float* out) {
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            out[r * 4 + c] = frame[c * 4 + r];
        }
        out[r * 4 + 3] = 0.0f;
    }
    for (int c = 0; c < 3; ++c) {
        out[12 + c] = -(frame[12] * frame[c * 4] + frame[13] * frame[c * 4 + 1] + frame[14] * frame[c * 4 + 2]);
    }
    out[15] = 1.0f;
}

}
