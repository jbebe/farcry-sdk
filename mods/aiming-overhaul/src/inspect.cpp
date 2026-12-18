// See inspect.h.
#include "inspect.h"

#include "ease.h"
#include "tuning.h"

#include <atomic>

namespace {
    // The pose at full: the gun turned across the view about its own middle, muzzle left, so its left
    // side faces the eye, pitched up a little and rolled toward the eye to show its top; then moved
    // right, out and up, metres, so the muzzle stays in view. Turned the other way the right forearm
    // crosses the view (seen in game).
    constexpr float kYaw = 1.2f;
    constexpr float kPitch = 0.15f;
    constexpr float kRoll = -0.4f;
    constexpr float kRight = 0.03f;
    constexpr float kAhead = 0.08f;
    constexpr float kUp = 0.06f;
    // Seconds to come all the way up, and back down.
    constexpr float kRaiseTime = 0.35f;
    constexpr float kLowerTime = 0.25f;

    std::atomic<bool> g_open{false};
    float g_amount = 0.0f;
}

void AimingOverhaul::Inspect::SetOpen(bool open) {
    g_open = open;
}

void AimingOverhaul::Inspect::Update(float seconds, bool carried) {
    if (!carried) {
        g_amount = 0.0f;
        return;
    }
    const bool open = g_open;
    g_amount = Approach(g_amount, open ? 1.0f : 0.0f, seconds / (open ? kRaiseTime : kLowerTime));
}

AimingOverhaul::Body::Offset AimingOverhaul::Inspect::Posed() {
    const float t = Ease(g_amount);
    if (Tuning::AtTheSide()) {
        return Body::AboutGrip(kYaw * t, kPitch * t, kRoll * t);
    }
    return Body::AboutGun(kYaw * t, kPitch * t) +
           Body::Offset{0.0f, 0.0f, kRoll * t, kRight * t, kAhead * t, kUp * t};
}

bool AimingOverhaul::Inspect::Blocked() {
    return g_amount > 0.0f || g_open;
}
