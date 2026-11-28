#include "seat.h"

#include "compass.h"
#include "engine.h"
#include "fcse_api.h"
#include "frames.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace MapOverhaul::Seat {

namespace {
    using Frames::Inverse;
    using Frames::Then;
    using V3 = std::array<float, 3>;
    // A rotation by rows, turning v into m * v.
    using M3 = std::array<V3, 3>;

    constexpr uint32_t kCamera = FCSE::Crc32("Camera");
    constexpr uint32_t kThigh = FCSE::Crc32("R Thigh");
    constexpr uint32_t kCalf = FCSE::Crc32("R Calf");
    constexpr uint32_t kUpperArm = FCSE::Crc32("R UpperArm");
    constexpr uint32_t kForearm = FCSE::Crc32("R Forearm");
    constexpr uint32_t kHand = FCSE::Crc32("R Hand");
    constexpr M3 kStill = {V3{1.0f, 0.0f, 0.0f}, V3{0.0f, 1.0f, 0.0f}, V3{0.0f, 0.0f, 1.0f}};
    constexpr float kPi = 3.14159265f;
    // Where the sheet is held: over the knee, lifted off the thigh's line so the view looked down as far as a
    // vehicle lets it sees the whole sheet, its far edge tipped up toward the eye.
    constexpr float kAlong = 0.38f;
    constexpr float kAbove = 0.28f;
    constexpr float kTip = 0.8726646f;
    // Where it is stowed: beside the thigh at the seat, along it from the hip and off it to the right; standing on
    // its right edge in the hand, its face out to the right, its axes as columns. On its way up it turns with the
    // hand and bows out to the right by kBow.
    constexpr float kAsideAlong = 0.15f;
    constexpr V3 kAside = {0.15f, 0.0f, 0.04f};
    constexpr M3 kAsideAxes = {V3{0.0f, 0.0f, 1.0f}, V3{0.34f, 0.94f, 0.0f}, V3{-0.94f, 0.34f, 0.0f}};
    constexpr float kBow = 0.06f;
    // How far out of its stowed place the sheet is when the hand has it: the hand leaves the game's own pose for
    // it over the first third of the way.
    constexpr float kTaken = 1.0f / 3.0f;
    // The hand's drift while it holds the sheet: the most it turns it about the body's x, y and z, radians, and
    // moves it along them, metres; each a slow wave and a quicker one, their rates in radians a second.
    constexpr V3 kDriftTurn = {0.03f, 0.02f, 0.025f};
    constexpr V3 kDriftMove = {0.006f, 0.005f, 0.008f};
    constexpr V3 kSlow = {0.71f, 0.53f, 0.89f};
    constexpr V3 kQuick = {2.3f, 1.9f, 2.9f};
    // How the sheet lags the seat's jolts: the spring that brings it back and its damping, a second; how much of
    // the seat's acceleration it feels; the most it lags, metres; and how long the seat's speed is smoothed over,
    // seconds.
    constexpr float kSpring = 40.0f;
    constexpr float kDamping = 9.0f;
    constexpr float kJolt = 0.2f;
    constexpr float kMostLag = 0.04f;
    constexpr float kSmoothing = 0.08f;
    // The sheet's root in the right hand's frame, holding its right edge as the left hand holds the left one on
    // foot, mirrored, as hold.py prints it.
    constexpr float kGrip[16] = {
        0.16926f,  -0.97062f, -0.171f,   0.0f,
        0.90995f,  0.08726f,  0.40543f,  0.0f,
        -0.37859f, -0.22422f, 0.89799f,  0.0f,
        -0.00598f, 0.1803f,   0.04904f,  1.0f,
    };
    constexpr size_t kMostBones = 256;

    int g_camera = -1;
    int g_thigh = -1;
    int g_calf = -1;
    int g_upperArm = -1;
    int g_forearm = -1;
    int g_hand = -1;
    // The bones each joint of the arm carries along: itself and everything below it.
    std::array<bool, kMostBones> g_carriedByUpperArm = {};
    std::array<bool, kMostBones> g_carriedByForearm = {};
    std::array<bool, kMostBones> g_carriedByHand = {};
    // Seconds the drift has run, and how far the sheet lags the seat along the body's axes.
    std::atomic<float> g_clock{0.0f};
    std::array<std::atomic<float>, 3> g_lag{};
    // On the game thread: how many frames the seat has been followed for, up to the two that give its speed, its
    // last place and smoothed speed, and the lag's speed.
    int g_ridden = 0;
    std::array<float, 3> g_seat = {};
    std::array<float, 3> g_seatSpeed = {};
    std::array<float, 3> g_lagSpeed = {};

    V3 operator+(const V3& a, const V3& b) { return {a[0] + b[0], a[1] + b[1], a[2] + b[2]}; }
    V3 operator-(const V3& a, const V3& b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
    V3 operator*(const V3& a, float s) { return {a[0] * s, a[1] * s, a[2] * s}; }
    float Dot(const V3& a, const V3& b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
    V3 Cross(const V3& a, const V3& b) {
        return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
    }
    float Length(const V3& a) { return std::sqrt(Dot(a, a)); }
    V3 Unit(const V3& a) { return a * (1.0f / std::max(Length(a), 1e-6f)); }

    V3 Apply(const M3& m, const V3& v) { return {Dot(m[0], v), Dot(m[1], v), Dot(m[2], v)}; }

    M3 Times(const M3& a, const M3& b) {
        M3 out{};
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                out[r][c] = a[r][0] * b[0][c] + a[r][1] * b[1][c] + a[r][2] * b[2][c];
            }
        }
        return out;
    }

    M3 Transposed(const M3& m) {
        return {V3{m[0][0], m[1][0], m[2][0]}, V3{m[0][1], m[1][1], m[2][1]}, V3{m[0][2], m[1][2], m[2][2]}};
    }

    V3 PlaceOf(const float* frame) { return {frame[12], frame[13], frame[14]}; }

    // A frame's axes as the columns of a rotation.
    M3 AxesOf(const float* frame) {
        return {V3{frame[0], frame[4], frame[8]}, V3{frame[1], frame[5], frame[9]}, V3{frame[2], frame[6], frame[10]}};
    }

    // A turn of `angle` radians about the unit axis k.
    M3 About(const V3& k, float angle) {
        const float s = std::sin(angle), c = std::cos(angle), t = 1.0f - c;
        return {V3{t * k[0] * k[0] + c, t * k[0] * k[1] - s * k[2], t * k[0] * k[2] + s * k[1]},
                V3{t * k[0] * k[1] + s * k[2], t * k[1] * k[1] + c, t * k[1] * k[2] - s * k[0]},
                V3{t * k[0] * k[2] - s * k[1], t * k[1] * k[2] + s * k[0], t * k[2] * k[2] + c}};
    }

    // The least turn taking the direction `from` onto `to`.
    M3 FromTo(const V3& from, const V3& to) {
        const V3 axis = Cross(from, to);
        const float s = Length(axis);
        return s < 1e-6f ? kStill : About(axis * (1.0f / s), std::atan2(s, Dot(from, to)));
    }

    // A turn taken only `share` of the way, about the same axis.
    M3 Partly(const M3& m, float share) {
        const V3 axis = {m[2][1] - m[1][2], m[0][2] - m[2][0], m[1][0] - m[0][1]};
        const float s = Length(axis) * 0.5f, c = (m[0][0] + m[1][1] + m[2][2] - 1.0f) * 0.5f;
        if (s < 1e-6f) {
            return share >= 1.0f ? m : kStill;
        }
        return About(Unit(axis), std::atan2(s, c) * share);
    }

    // Turns every bone a joint carries about a pivot.
    void Turn(uint8_t* body, const std::array<bool, kMostBones>& carried, const M3& turn, const V3& pivot) {
        const uint32_t count = std::min<uint32_t>(Engine::BoneCount(body), kMostBones);
        for (uint32_t i = 0; i < count; ++i) {
            if (!carried[i]) {
                continue;
            }
            float* frame = Engine::Model(body, i);
            for (int row = 0; row < 3; ++row) {
                const V3 axis = Apply(turn, {frame[row * 4], frame[row * 4 + 1], frame[row * 4 + 2]});
                std::copy(axis.begin(), axis.end(), frame + row * 4);
            }
            const V3 place = pivot + Apply(turn, PlaceOf(frame) - pivot);
            std::copy(place.begin(), place.end(), frame + 12);
        }
    }

    void Carried(uint8_t* body, int joint, std::array<bool, kMostBones>& carried) {
        carried.fill(false);
        const uint32_t count = std::min<uint32_t>(Engine::BoneCount(body), kMostBones);
        for (uint32_t i = 0; i < count; ++i) {
            const int parent = Engine::BoneParent(body, i);
            carried[i] = static_cast<int>(i) == joint || (parent >= 0 && static_cast<uint32_t>(parent) < i && carried[parent]);
        }
    }

    // The right arm bent so the hand holds what `grip` places in it, its frame in the hand's, at `sheet`, as far
    // as `weight`, 0 to 1, from the game's own pose.
    void Reach(uint8_t* body, const float* sheet, const float* grip, float weight) {
        if (weight <= 0.0f) {
            return;
        }
        float fromGrip[16], held[16];
        Inverse(grip, fromGrip);
        Then(fromGrip, sheet, held);
        const V3 shoulder = PlaceOf(Engine::Model(body, g_upperArm));
        const V3 elbow = PlaceOf(Engine::Model(body, g_forearm));
        const V3 wrist = PlaceOf(Engine::Model(body, g_hand));
        const V3 goal = wrist + (PlaceOf(held) - wrist) * weight;
        const float upper = Length(elbow - shoulder), lower = Length(wrist - elbow);
        const float span = Length(goal - shoulder);
        if (span < 1e-4f || upper < 1e-4f || lower < 1e-4f) {
            return;
        }
        // The elbow bends in the plane it bends in now, as far as the shoulder-to-goal span asks.
        const V3 toward = (goal - shoulder) * (1.0f / span);
        const float reach = std::clamp(span, std::fabs(upper - lower) + 1e-3f, upper + lower - 1e-3f);
        V3 bend = (elbow - shoulder) - toward * Dot(elbow - shoulder, toward);
        if (Length(bend) < 1e-4f) {
            bend = V3{0.0f, 0.0f, -1.0f} - toward * toward[2];
        }
        bend = Unit(bend);
        const float cosine = std::clamp((upper * upper + reach * reach - lower * lower) / (2.0f * upper * reach), -1.0f, 1.0f);
        const V3 bentElbow = shoulder + (toward * cosine + bend * std::sqrt(1.0f - cosine * cosine)) * upper;
        Turn(body, g_carriedByUpperArm, FromTo(Unit(elbow - shoulder), Unit(bentElbow - shoulder)), shoulder);
        const V3 reached = shoulder + toward * reach;
        const V3 movedWrist = PlaceOf(Engine::Model(body, g_hand));
        Turn(body, g_carriedByForearm, FromTo(Unit(movedWrist - bentElbow), Unit(reached - bentElbow)), bentElbow);
        // The hand turned onto its grip on the edge.
        const M3 onto = Times(AxesOf(held), Transposed(AxesOf(Engine::Model(body, g_hand))));
        Turn(body, g_carriedByHand, Partly(onto, weight), reached);
    }
}

bool Find(uint8_t* body) {
    g_camera = Engine::FindBone(body, kCamera);
    g_thigh = Engine::FindBone(body, kThigh);
    g_calf = Engine::FindBone(body, kCalf);
    g_upperArm = Engine::FindBone(body, kUpperArm);
    g_forearm = Engine::FindBone(body, kForearm);
    g_hand = Engine::FindBone(body, kHand);
    if (Engine::BoneCount(body) > kMostBones ||
        std::min({g_camera, g_thigh, g_calf, g_upperArm, g_forearm, g_hand}) < 0) {
        return false;
    }
    Carried(body, g_upperArm, g_carriedByUpperArm);
    Carried(body, g_forearm, g_carriedByForearm);
    Carried(body, g_hand, g_carriedByHand);
    return true;
}

void Ride(const float* seat, float seconds) {
    g_clock = g_clock + seconds;
    if (seat == nullptr || seconds <= 0.0f) {
        g_ridden = 0;
        g_lagSpeed = {};
        for (auto& lag : g_lag) {
            lag = 0.0f;
        }
        return;
    }
    // The seat's acceleration from its place, its speed smoothed first, felt along the body's axes.
    const float smoothing = std::min(1.0f, seconds / kSmoothing);
    std::array<float, 3> felt = {};
    for (int k = 0; k < 3; ++k) {
        const float speed = (seat[12 + k] - g_seat[k]) / seconds;
        const float smoothed = g_ridden < 2 ? speed : g_seatSpeed[k] + (speed - g_seatSpeed[k]) * smoothing;
        const float accelerating = g_ridden < 2 ? 0.0f : (smoothed - g_seatSpeed[k]) / seconds;
        g_seat[k] = seat[12 + k];
        g_seatSpeed[k] = smoothed;
        for (int axis = 0; axis < 3; ++axis) {
            felt[axis] += accelerating * seat[axis * 4 + k];
        }
    }
    g_ridden = std::min(g_ridden + 1, 2);
    // The hand lags the seat as a damped spring would, and no further than kMostLag.
    for (int axis = 0; axis < 3; ++axis) {
        const float lag = g_lag[axis];
        g_lagSpeed[axis] += (-felt[axis] * kJolt - lag * kSpring - g_lagSpeed[axis] * kDamping) * seconds;
        g_lag[axis] = std::clamp(lag + g_lagSpeed[axis] * seconds, -kMostLag, kMostLag);
    }
}

void Sheet(uint8_t* body, float out, float* sheet) {
    const V3 hip = PlaceOf(Engine::Model(body, g_thigh));
    const V3 along = Unit(PlaceOf(Engine::Model(body, g_calf)) - hip);
    const float c = std::cos(kTip), s = std::sin(kTip);
    const M3 held = {V3{1.0f, 0.0f, 0.0f}, V3{0.0f, c, -s}, V3{0.0f, s, c}};
    const V3 heldPlace = hip + along * kAlong + V3{0.0f, 0.0f, kAbove};
    const V3 aside = hip + along * kAsideAlong + kAside;
    M3 axes = Times(Partly(Times(held, Transposed(kAsideAxes)), out), kAsideAxes);
    V3 place = aside + (heldPlace - aside) * out + V3{kBow * std::sin(kPi * out), 0.0f, 0.0f};
    // Held, the hand drifts and lags the seat's jolts.
    const float clock = g_clock;
    for (int k = 0; k < 3; ++k) {
        const float wave = 0.7f * std::sin(kSlow[k] * clock + k) + 0.3f * std::sin(kQuick[k] * clock + 2.0f * k);
        V3 axis = {};
        axis[k] = 1.0f;
        axes = Times(About(axis, kDriftTurn[k] * wave * out), axes);
        place[k] += (kDriftMove[k] * wave + g_lag[k]) * out;
    }
    for (int r = 0; r < 3; ++r) {
        sheet[r * 4] = axes[0][r];
        sheet[r * 4 + 1] = axes[1][r];
        sheet[r * 4 + 2] = axes[2][r];
        sheet[r * 4 + 3] = 0.0f;
    }
    std::copy(place.begin(), place.end(), sheet + 12);
    sheet[15] = 1.0f;
}

void InView(uint8_t* body, const float* sheet, float* root) {
    float view[16];
    Inverse(Engine::Model(body, g_camera), view);
    Then(sheet, view, root);
}

void Hold(uint8_t* body, float out, bool compass) {
    float sheet[16], needle[16];
    Sheet(body, out, sheet);
    if (compass) {
        Compass::NeedleInHand(needle);
    }
    Reach(body, sheet, compass ? needle : kGrip, std::min(1.0f, out / kTaken));
}

}
