// Vector helpers for what is placed with a gun's root matrix: the laser, the holographic sight and a
// scope's lens.
#pragma once

#include <cmath>

namespace AimingOverhaul {

// The point `local` through the world matrix `m` (sixteen floats, axes as rows, then the position).
inline void Transform(const float m[16], const float local[3], float world[3]) {
    for (int i = 0; i < 3; i++) {
        world[i] = local[0] * m[i] + local[1] * m[4 + i] + local[2] * m[8 + i] + m[12 + i];
    }
}

inline float Dot(const float a[3], const float b[3]) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

inline void Cross(const float a[3], const float b[3], float out[3]) {
    out[0] = a[1] * b[2] - a[2] * b[1];
    out[1] = a[2] * b[0] - a[0] * b[2];
    out[2] = a[0] * b[1] - a[1] * b[0];
}

// The unit vector along `v`; false for none.
inline bool Normalise(float v[3]) {
    const float length = std::sqrt(Dot(v, v));
    if (!(length > 1.0e-6f) || !std::isfinite(length)) {
        return false;
    }
    for (int i = 0; i < 3; i++) {
        v[i] /= length;
    }
    return true;
}

// The view's right and up for the unit `forward` and the world's up; false looking straight up or down.
inline bool ViewBasis(const float forward[3], float right[3], float up[3]) {
    constexpr float kWorldUp[3] = {0.0f, 0.0f, 1.0f};
    Cross(forward, kWorldUp, right);
    if (!Normalise(right)) {
        return false;
    }
    Cross(right, forward, up);
    return true;
}

}
