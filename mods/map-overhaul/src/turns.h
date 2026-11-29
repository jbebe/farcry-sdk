// Points and turns in the body's frame (x right, y ahead, z up). A turn is 3x3 rows, taking v to m * v; a frame
// is 4x4 rows, its x, y and z axes, then its place.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace MapOverhaul::Turns {

using V3 = std::array<float, 3>;
using M3 = std::array<V3, 3>;

inline constexpr M3 kStill = {V3{1.0f, 0.0f, 0.0f}, V3{0.0f, 1.0f, 0.0f}, V3{0.0f, 0.0f, 1.0f}};

inline V3 operator+(const V3& a, const V3& b) { return {a[0] + b[0], a[1] + b[1], a[2] + b[2]}; }
inline V3 operator-(const V3& a, const V3& b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
inline V3 operator*(const V3& a, float s) { return {a[0] * s, a[1] * s, a[2] * s}; }
inline float Dot(const V3& a, const V3& b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
inline V3 Cross(const V3& a, const V3& b) {
    return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
}
inline float Length(const V3& a) { return std::sqrt(Dot(a, a)); }
inline V3 Unit(const V3& a) { return a * (1.0f / std::max(Length(a), 1e-6f)); }

inline V3 Apply(const M3& m, const V3& v) { return {Dot(m[0], v), Dot(m[1], v), Dot(m[2], v)}; }

inline M3 Times(const M3& a, const M3& b) {
    M3 out{};
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            out[r][c] = a[r][0] * b[0][c] + a[r][1] * b[1][c] + a[r][2] * b[2][c];
        }
    }
    return out;
}

inline M3 Transposed(const M3& m) {
    return {V3{m[0][0], m[1][0], m[2][0]}, V3{m[0][1], m[1][1], m[2][1]}, V3{m[0][2], m[1][2], m[2][2]}};
}

inline V3 PlaceOf(const float* frame) { return {frame[12], frame[13], frame[14]}; }

// A frame's axes as the columns of a turn.
inline M3 AxesOf(const float* frame) {
    return {V3{frame[0], frame[4], frame[8]}, V3{frame[1], frame[5], frame[9]}, V3{frame[2], frame[6], frame[10]}};
}

// A turn of `angle` radians about the unit axis k.
inline M3 About(const V3& k, float angle) {
    const float s = std::sin(angle), c = std::cos(angle), t = 1.0f - c;
    return {V3{t * k[0] * k[0] + c, t * k[0] * k[1] - s * k[2], t * k[0] * k[2] + s * k[1]},
            V3{t * k[0] * k[1] + s * k[2], t * k[1] * k[1] + c, t * k[1] * k[2] - s * k[0]},
            V3{t * k[0] * k[2] - s * k[1], t * k[1] * k[2] + s * k[0], t * k[2] * k[2] + c}};
}

// The least turn taking the direction `from` onto `to`.
inline M3 FromTo(const V3& from, const V3& to) {
    const V3 axis = Cross(from, to);
    const float s = Length(axis);
    return s < 1e-6f ? kStill : About(axis * (1.0f / s), std::atan2(s, Dot(from, to)));
}

// A turn taken only `share` of the way, about the same axis.
inline M3 Partly(const M3& m, float share) {
    const V3 axis = {m[2][1] - m[1][2], m[0][2] - m[2][0], m[1][0] - m[0][1]};
    const float s = Length(axis) * 0.5f, c = (m[0][0] + m[1][1] + m[2][2] - 1.0f) * 0.5f;
    if (s < 1e-6f) {
        return share >= 1.0f ? m : kStill;
    }
    return About(Unit(axis), std::atan2(s, c) * share);
}

// A frame turned about a pivot: its axes turned, and its place swung round the pivot.
inline void TurnFrame(float* frame, const M3& turn, const V3& pivot) {
    for (int row = 0; row < 3; ++row) {
        const V3 axis = Apply(turn, {frame[row * 4], frame[row * 4 + 1], frame[row * 4 + 2]});
        std::copy(axis.begin(), axis.end(), frame + row * 4);
    }
    const V3 place = pivot + Apply(turn, PlaceOf(frame) - pivot);
    std::copy(place.begin(), place.end(), frame + 12);
}

}
