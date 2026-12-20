// See scope_inertia.h.
#include "scope_inertia.h"

#include "ease.h"
#include "engine/aim.h"
#include "eyepiece.h"
#include "math3.h"
#include "scopes.h"
#include "stance.h"
#include "tuning.h"

#include <algorithm>
#include <cmath>

namespace {
    using AimingOverhaul::kDegree;
    // Radians a second the spring rings at: critically damped, it settles in about 0.3 s.
    constexpr float kOmega = 20.0f;
    // How far the scope points off the view for the lag the spring has: a turn at 2 radians a second
    // holds it 2 * 2 / kOmega radians behind, of which this much shows, half a degree, and at most
    // kMostTurn.
    constexpr float kTurnShare = 0.5f * kDegree / (2.0f * 2.0f / kOmega);
    constexpr float kMostTurn = 1.5f * kDegree;
    // How much of the lag behind the body's acceleration shows, in metres, 3.7 mm for a step of 1
    // metre a second, and at most kMostSlide.
    constexpr float kBodyShare = 0.2f;
    constexpr float kMostSlide = 0.006f;
    // How many exit pupil radii below the eye the scope starts as its picture comes up.
    constexpr float kStartBelow = 1.5f;

    // The most the body's speed changes in a frame, in metres a second.
    constexpr float kMostStep = 3.0f;

    // How far the scope is behind the view's turn, right and up, in radians; how far it is behind the
    // body's, right and ahead, and how far below the eye it rose from, in metres.
    AimingOverhaul::Spring g_turnRight;
    AimingOverhaul::Spring g_turnUp;
    AimingOverhaul::Spring g_slideRight;
    AimingOverhaul::Spring g_slideAhead;
    AimingOverhaul::Spring g_rise;
    // How far the held scope is turned about the eye to bring its axis onto the view, up and left in
    // radians, and the share of the way it comes there each sixtieth of a second.
    float g_alignPitch = 0.0f;
    float g_alignYaw = 0.0f;
    constexpr float kAlignShare = 0.2f;
    const uint8_t* g_alignedFor = nullptr;

    // How far the scope was held last frame, which tells the frame its picture came up.
    float g_held = 0.0f;
}

void AimingOverhaul::ScopeInertia::Update(float seconds) {
    if (seconds <= 0.0f) {
        return;
    }
    const float held = Eyepiece::Held();
    const Scopes::Scope* scope = Scopes::InHand();
    if (Scopes::Weapon() != g_alignedFor) {
        g_alignedFor = Scopes::Weapon();
        g_alignPitch = g_alignYaw = 0.0f;
    }
    if (held > 0.0f) {
        const float inertia = Tuning::Sights().scopeInertia * held;
        // The look's turn leaves the scope behind by that much.
        const Aim::Turning turn = Aim::Turned();
        g_turnRight.x -= turn.right * seconds * inertia;
        g_turnUp.x -= turn.up * seconds * inertia;

        // The body's change of speed along and across the view does the same.
        float forward[3];
        Aim::Forward(forward);
        const float level = std::hypot(forward[0], forward[1]);
        float step[2];
        if (Stance::GroundStep(step) && level > 0.01f) {
            step[0] = std::clamp(step[0], -kMostStep, kMostStep);
            step[1] = std::clamp(step[1], -kMostStep, kMostStep);
            g_slideAhead.v -= (step[0] * forward[0] + step[1] * forward[1]) / level * inertia;
            g_slideRight.v -= (step[0] * forward[1] - step[1] * forward[0]) / level * inertia;
        }

        // As the picture comes up the scope is below the eye, and rises.
        if (g_held == 0.0f && scope != nullptr) {
            g_rise.x = -kStartBelow * scope->ExitPupilRadius();
            g_rise.v = 0.0f;
        }

        // The scope's axis is brought onto the view, so the lens sits at the screen's middle with the
        // reticle: what is left of the gun's own pitch and yaw is what the turn so far did not take out.
        // Only once the scope is fully up, as the game's raise would otherwise be chased and overshot.
        if (held >= 1.0f) {
            float axisPitch, axisYaw, lagPitch, lagYaw;
            Eyepiece::AxisOffView(axisPitch, axisYaw);
            Angles(lagPitch, lagYaw);
            const float share = PerFrameShare(kAlignShare, seconds);
            g_alignPitch += share * (lagPitch - axisPitch);
            g_alignYaw += share * (lagYaw - axisYaw);
        }
    }
    g_held = held;

    for (Spring* spring : {&g_turnRight, &g_turnUp, &g_slideRight, &g_slideAhead, &g_rise}) {
        spring->Settle(kOmega, seconds);
    }
}

void AimingOverhaul::ScopeInertia::Angles(float& pitch, float& yaw) {
    // The scope behind the view's right turn points left, behind an upward one points down.
    yaw = SoftLimit(-g_turnRight.x * kTurnShare, kMostTurn);
    pitch = SoftLimit(g_turnUp.x * kTurnShare, kMostTurn);
}

void AimingOverhaul::ScopeInertia::Turn(float direction[3]) {
    float pitch, yaw;
    Angles(pitch, yaw);
    float right[3];
    float up[3];
    if (!ViewBasis(direction, right, up)) {
        return;
    }
    for (int i = 0; i < 3; i++) {
        direction[i] += std::tan(pitch) * up[i] - std::tan(yaw) * right[i];
    }
    Normalise(direction);
}

AimingOverhaul::Body::Offset AimingOverhaul::ScopeInertia::Posed() {
    float pitch, yaw;
    Angles(pitch, yaw);
    const Body::Offset turned = Body::AboutEye(pitch + g_held * g_alignPitch, yaw + g_held * g_alignYaw);
    return turned + Body::Offset{0.0f, 0.0f, 0.0f, SoftLimit(g_slideRight.x * kBodyShare, kMostSlide),
                                 SoftLimit(g_slideAhead.x * kBodyShare, kMostSlide), g_rise.x};
}
