// Every gun held as near the eye as suits it. See place.h.
#include "place.h"

#include "ease.h"
#include "engine/aim.h"
#include "eyepiece.h"
#include "tuning.h"

#include <atomic>

namespace {
    // Metres a second the gun moves at most toward its place, so a gun drawn after another comes up
    // where it belongs without a jump.
    constexpr float kMostSpeed = 0.5f;

    std::atomic<bool> g_enabled{true};
    // How far forward of the gun the eye is now.
    float g_ahead = 0.0f;
}

void AimingOverhaul::Place::Update(float seconds, bool carried) {
    const Tuning::Values& held = Tuning::InHand();
    const float raised = Aim::Raised();
    // Down a scope's lens the eye settles behind the lens instead.
    const float aim = Eyepiece::LensCarried() ? 0.0f : held.aimEyeAhead;
    const float target = g_enabled && carried ? held.hipEyeAhead * (1.0f - raised) + aim * raised : 0.0f;
    g_ahead = Approach(g_ahead, target, kMostSpeed * seconds);
}

AimingOverhaul::Body::Offset AimingOverhaul::Place::Posed() {
    return {0.0f, 0.0f, 0.0f, 0.0f, -g_ahead, 0.0f};
}

void AimingOverhaul::Place::SetEnabled(bool enabled) {
    g_enabled = enabled;
}
