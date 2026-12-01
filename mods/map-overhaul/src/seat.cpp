#include "seat.h"

#include "arm.h"
#include "compass.h"
#include "engine.h"
#include "fcse_api.h"
#include "frames.h"
#include "turns.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>

namespace MapOverhaul::Seat {

namespace {
    using namespace Turns;
    using Frames::Inverse;
    using Frames::Then;

    constexpr uint32_t kCamera = FCSE::Crc32("Camera");
    constexpr uint32_t kThigh = FCSE::Crc32("R Thigh");
    constexpr uint32_t kCalf = FCSE::Crc32("R Calf");
    constexpr float kPi = 3.14159265f;
    // Where the sheet's middle is held, in the body's frame: from the car's steering wheel, behind it toward the
    // chest, right of its middle and a little above, where the user tuned it in the Jeep Liberty, so every car's
    // wheel leaves it the same room; and in a car without one, from the thigh, over the knee and lifted off its
    // line, as that put it in the Liberty. Its far edge is tipped up toward the eye.
    constexpr V3 kFromWheel = {0.074f, -0.142f, 0.08f};
    constexpr float kAlong = 0.38f;
    constexpr V3 kOffThigh = {-0.07f, -0.05f, 0.41f};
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

    int g_camera = -1;
    int g_thigh = -1;
    int g_calf = -1;
    Arm::Bones g_arm;
    // Seconds the drift has run, how far the sheet lags the seat along the body's axes, and the steering wheel's
    // place in the body's frame, while the car has one.
    std::atomic<float> g_clock{0.0f};
    std::array<std::atomic<float>, 3> g_lag{};
    std::array<std::atomic<float>, 3> g_wheel{};
    std::atomic<bool> g_hasWheel{false};
    // On the game thread: how many frames the seat has been followed for, up to the two that give its speed, its
    // last place and smoothed speed, and the lag's speed.
    int g_ridden = 0;
    std::array<float, 3> g_seat = {};
    std::array<float, 3> g_seatSpeed = {};
    std::array<float, 3> g_lagSpeed = {};

}

bool Find(uint8_t* body) {
    g_camera = Engine::FindBone(body, kCamera);
    g_thigh = Engine::FindBone(body, kThigh);
    g_calf = Engine::FindBone(body, kCalf);
    return std::min({g_camera, g_thigh, g_calf}) >= 0 && Arm::Find(body, 'R', g_arm);
}

void Ride(const float* seat, const float* wheel, float seconds) {
    g_clock = g_clock + seconds;
    if (seat != nullptr && wheel != nullptr) {
        float fromSeat[16], inBody[16];
        Inverse(seat, fromSeat);
        Then(wheel, fromSeat, inBody);
        for (int k = 0; k < 3; ++k) {
            g_wheel[k] = inBody[12 + k];
        }
    }
    g_hasWheel = seat != nullptr && wheel != nullptr;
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
    const V3 heldPlace = g_hasWheel ? V3{g_wheel[0], g_wheel[1], g_wheel[2]} + kFromWheel : hip + along * kAlong + kOffThigh;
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

void Hold(uint8_t* body, float taken, float swap, bool compass) {
    float sheet[16], needle[16], fromGrip[16], held[16];
    Sheet(body, taken * swap, sheet);
    if (compass) {
        Compass::NeedleInHand(needle);
    }
    // The hand where what it grips, its frame in the hand's, is at the sheet.
    Inverse(compass ? needle : kGrip, fromGrip);
    Then(fromGrip, sheet, held);
    Arm::Reach(body, g_arm, held, std::min(1.0f, taken / kTaken));
}

}
