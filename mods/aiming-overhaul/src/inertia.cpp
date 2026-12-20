// The arms' slide behind the look's turn. See inertia.h.
#include "inertia.h"

#include "ease.h"
#include "engine/turn_slide.h"
#include "weight.h"

#include <algorithm>
#include <atomic>
#include <cmath>

namespace {
    using AimingOverhaul::kDegree;
    // The turn's rate counts up to kFastest radians a second, and nought below kSlowest.
    constexpr float kFastest = 185.0f * kDegree;
    constexpr float kSlowest = 1.0f * kDegree;
    // Radians a second below which the followed turn is at rest.
    constexpr float kRest = 0.01f * kDegree;
    // Metres the arms slide for each radian a second: three times the game's sideways slide, which is
    // 1.1 cm at 126 degrees a second.
    constexpr float kSlidePerRate = 3.0f * 0.011f / (126.0f * kDegree);
    // Radians the arms point behind the turn for each radian a second, 6 degrees at 126 degrees a
    // second, and at most kMostLag.
    constexpr float kLagPerRate = 6.0f / 126.0f;
    constexpr float kMostLag = 12.0f * kDegree;
    // Down the sights the gun turns about its own middle instead, its muzzle leading the turn and its
    // stock trailing: radians per radian a second, 2.25 degrees at 126 degrees a second, and at most
    // kMostSightTurn.
    constexpr float kSightTurnPerRate = 2.25f / 126.0f;
    constexpr float kMostSightTurn = 6.0f * kDegree;
    // Seconds the slide takes to follow the turn and come back: kLightBack for a gun of kLight
    // kilograms up to kHeavyBack for one of kHeavy, stretched up to kTwitch times after a turn at
    // kFastest, which is forgotten over kTwitchFade seconds.
    constexpr float kLight = 1.0f;
    constexpr float kHeavy = 7.5f;
    constexpr float kLightBack = 0.2f;
    constexpr float kHeavyBack = 0.6f;
    constexpr float kTwitch = 1.5f;
    constexpr float kTwitchFade = 1.0f;

    std::atomic<bool> g_enabled{true};
    // Whether the game's own slide could be taken over; without it the arms are left to the game.
    bool g_owns = false;
    // The turn as the arms follow it, in radians a second; how hard the last twitch was, nought to
    // one; how much of the slide shows, all of it but down the sights.
    std::atomic<float> g_right{0.0f};
    std::atomic<float> g_up{0.0f};
    float g_twitch = 0.0f;
    float g_free = 1.0f;

    float Rate(float rate) {
        const float clamped = std::clamp(rate, -kFastest, kFastest);
        return std::fabs(clamped) < kSlowest ? 0.0f : clamped;
    }
}

bool AimingOverhaul::Inertia::Install() {
    g_owns = TurnSlide::Install();
    return g_owns;
}

void AimingOverhaul::Inertia::Update(float seconds, float aimed) {
    TurnSlide::SetTaken(g_enabled);
    if (seconds <= 0.0f) {
        return;
    }
    const Aim::Turning turn = Aim::Turned();
    const float right = Rate(turn.right);
    const float up = Rate(turn.up);
    g_twitch = (std::max)(std::hypot(right, up) / kFastest, g_twitch * std::exp(-seconds / kTwitchFade));
    const float heavy = std::clamp((Weight::Kilograms() - kLight) / (kHeavy - kLight), 0.0f, 1.0f);
    const float back = std::lerp(kLightBack, kHeavyBack, heavy) * std::lerp(1.0f, kTwitch, g_twitch);
    g_right = FollowToRest(g_right, right, seconds, back, kRest);
    g_up = FollowToRest(g_up, up, seconds, back, kRest);
    g_free = 1.0f - aimed;
}

void AimingOverhaul::Inertia::Drop() {
    TurnSlide::SetTaken(false);
    g_right = 0.0f;
    g_up = 0.0f;
    g_twitch = 0.0f;
}

AimingOverhaul::Body::Offset AimingOverhaul::Inertia::Posed() {
    if (!g_enabled || !g_owns) {
        return {};
    }
    // At the hip, turning right the arms slide and point left; pitching up, they slide and point down.
    const float slide = -kSlidePerRate * g_free;
    const float lag = kLagPerRate * g_free;
    const Body::Offset hip = {SoftLimit(lag * g_right, kMostLag), SoftLimit(-lag * g_up, kMostLag),
                              0.0f, slide * g_right, 0.0f, slide * g_up};
    float yaw, pitch;
    SightTurned(yaw, pitch);
    return hip + Body::AboutGun(yaw, pitch);
}

void AimingOverhaul::Inertia::SightTurned(float& yaw, float& pitch) {
    yaw = pitch = 0.0f;
    if (!g_enabled || !g_owns) {
        return;
    }
    // Turning right the muzzle leads right; pitching up, it leads up.
    const float lead = kSightTurnPerRate * (1.0f - g_free);
    yaw = SoftLimit(-lead * g_right, kMostSightTurn);
    pitch = SoftLimit(lead * g_up, kMostSightTurn);
}

void AimingOverhaul::Inertia::SetEnabled(bool enabled) {
    g_enabled = enabled;
}
