// Easing a value over time.
#pragma once

#include <algorithm>
#include <chrono>
#include <cmath>
#include <numbers>

namespace AimingOverhaul {

inline constexpr float kDegree = std::numbers::pi_v<float> / 180.0f;

// Seconds on a steady clock.
inline double Now() {
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

// Smoothstep, nought to one.
inline float Ease(float linear) {
    return linear * linear * (3.0f - 2.0f * linear);
}

// How far along `seconds` is of `span` seconds, eased, from nought to one.
inline float Through(double seconds, float span) {
    return Ease(std::clamp(static_cast<float>(seconds) / span, 0.0f, 1.0f));
}

// How far a pulse is along `seconds` in, from nought to one: risen over `rise` seconds, clearing
// from `hold` seconds, gone by `gone`.
inline float Pulse(double seconds, float rise, float hold, float gone) {
    return Through(seconds, rise) * (1.0f - Through(seconds - hold, gone - hold));
}

// `value` moved toward `target` by at most `step`.
inline float Approach(float value, float target, float step) {
    return target > value ? (std::min)(value + step, target) : (std::max)(value - step, target);
}

// The share of the way to a target one frame at 60 frames a second covers at `perFrame`, for a frame of
// `seconds`: the same speed at any frame rate.
inline float PerFrameShare(float perFrame, double seconds) {
    return 1.0f - std::pow(1.0f - perFrame, static_cast<float>(seconds * 60.0));
}

// `value` moved toward `target` as a lag of `lag` seconds would over `seconds`.
inline float Follow(float value, float target, float seconds, float lag) {
    return value + (target - value) * (1.0f - std::exp(-seconds / lag));
}

// The same, and nought exactly once it is within `rest` of a target of nought, so a pose that
// follows it stops changing and is not posed again.
inline float FollowToRest(float value, float target, float seconds, float lag, float rest) {
    if (value == 0.0f && target == 0.0f) {
        return 0.0f;
    }
    const float next = Follow(value, target, seconds, lag);
    return target == 0.0f && std::fabs(next) < rest ? 0.0f : next;
}

// `value` as it is when small, eased toward `most` as it grows.
inline float SoftLimit(float value, float most) {
    return most * std::tanh(value / most);
}

// A damped spring: where it is and how fast it moves.
struct Spring {
    float x = 0.0f;
    float v = 0.0f;

    // Strikes it so that, from rest and damped not to swing, it peaks `peak` out 1 / omega seconds
    // later.
    void Strike(float peak, float omega) {
        v += peak * omega * std::numbers::e_v<float>;
    }

    // Steps toward nought over `seconds`, ringing at `omega` and damped not to swing past it,
    // exactly however long the step; at rest once it is close.
    void Settle(float omega, float seconds) {
        if (x == 0.0f && v == 0.0f) {
            return;
        }
        const float decay = std::exp(-omega * seconds);
        const float rising = v + omega * x;
        const float at = x + rising * seconds;
        x = at * decay;
        v = (rising - omega * at) * decay;
        Rest();
    }

private:
    void Rest() {
        if (std::fabs(x) < 1e-4f && std::fabs(v) < 1e-3f) {
            x = v = 0.0f;
        }
    }
};

}
