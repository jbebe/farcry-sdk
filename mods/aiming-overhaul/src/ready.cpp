// The gun kept low after a sprint. See ready.h.
#include "ready.h"

#include "ease.h"
#include "fcse_api.h"

#include <algorithm>
#include <atomic>

namespace {
    constexpr uint32_t kFire = FCSE::Crc32("startshooting");
    constexpr uint32_t kAim = FCSE::Crc32("startironsight");

    // Seconds the gun takes to come up, and the end of a sprint holds it, the first and the second
    // more for each kilogram it weighs; and seconds for it to go low as a sprint starts.
    constexpr float kRaise = 0.25f;
    constexpr float kRaisePerKilogram = 0.03f;
    constexpr float kLower = 0.2f;
    // How far the gun is held low, in radians down and in metres.
    constexpr float kLoweredPitch = 0.35f;
    constexpr float kLoweredDrop = 0.04f;

    std::atomic<bool> g_enabled{true};
    // How far the gun is lowered, from nought to one; whether a raise was asked for since the sprint
    // began; whether the player sprinted last frame; and the seconds the sprint's end still holds.
    float g_lowered = 0.0f;
    std::atomic<bool> g_raise{false};
    bool g_sprinting = false;
    float g_held = 0.0f;
}

void AimingOverhaul::Ready::Update(float seconds, bool sprinting, float kilograms, bool gunInHands) {
    if (!g_enabled || !gunInHands) {
        Drop();
        return;
    }
    const float rise = kRaise + kRaisePerKilogram * kilograms;
    if (sprinting && !g_sprinting) {
        g_raise = false;
    } else if (!sprinting && g_sprinting) {
        g_held = rise;
    }
    g_sprinting = sprinting;
    g_held = (std::max)(0.0f, g_held - seconds);
    if (sprinting) {
        g_lowered = Approach(g_lowered, 1.0f, seconds / kLower);
    } else if (g_raise) {
        g_lowered = Approach(g_lowered, 0.0f, seconds / rise);
        g_raise = g_lowered > 0.0f;
    }
}

void AimingOverhaul::Ready::OnSignal(uint32_t signal) {
    if (signal == kFire || signal == kAim) {
        g_raise = true;
    }
}

void AimingOverhaul::Ready::Drop() {
    g_lowered = 0.0f;
    g_raise = false;
    g_sprinting = false;
    g_held = 0.0f;
}

bool AimingOverhaul::Ready::Holding() {
    return g_sprinting || g_held > 0.0f;
}

AimingOverhaul::Body::Offset AimingOverhaul::Ready::Posed() {
    const float lowered = Ease(g_lowered);
    return {0.0f, -kLoweredPitch * lowered, 0.0f, 0.0f, 0.0f, -kLoweredDrop * lowered};
}

void AimingOverhaul::Ready::SetEnabled(bool enabled) {
    g_enabled = enabled;
}
