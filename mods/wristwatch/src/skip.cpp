// Skipping time from the raised watch away from any bed, by running the day's clock fast.
#include "skip.h"

#include "engine/ai.h"
#include "engine/clock.h"
#include "engine/lua.h"
#include "engine/memory.h"
#include "engine/player.h"
#include "engine/safehouse.h"
#include "engine/sound.h"
#include "fcse_api.h"
#include "raise.h"
#include "watch.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace {
    using Wristwatch::Field;
    namespace Clock = Wristwatch::Clock;
    namespace Player = Wristwatch::Player;
    namespace Raise = Wristwatch::Raise;

    // The strategy's dial offset, radians ahead of now, and its control mode.
    constexpr ptrdiff_t kStrategyOffset = 0x74;
    constexpr ptrdiff_t kStrategyControlMode = 0x80;

    constexpr float kAlertRadius = 200.0f;
    constexpr float kTurn = 2.0f * std::numbers::pi_v<float>;
    constexpr float kMinutesInHalfDay = 720.0f;
    constexpr float kSecondsInDay = 86400.0f;
    // Real seconds a skip may take at most.
    constexpr float kLimit = 20.0f;

    constexpr uint32_t kSoundStart = 0x004E1F1D;
    constexpr uint32_t kSoundStop = 0x004E1F1F;
    constexpr int32_t kSoundType = 12;
    constexpr uint32_t kPreset = 0x63276AB2;
    constexpr char kLock[] = "PushPlayerActionMap(\"cinematic_nopausemenu\")";
    constexpr char kUnlock[] = "PopPlayerActionMap(\"cinematic_nopausemenu\")";

    // The stock sleep's time scale by the fraction of the way: points, flat after the last.
    struct Point {
        float at;
        float scale;
    };
    constexpr Point kCurve[] = {{0.0f, 996.0f}, {0.1009f, 6003.0f}, {0.8994f, 6003.0f}, {0.9696f, 1033.0f}, {0.9991f, 209.0f}};

    bool g_enabled = false;
    bool g_running = false;
    uint8_t* g_pawn = nullptr;
    float g_savedScale = 0.0f;
    float g_total = 0.0f;
    float g_toGo = 0.0f;
    float g_elapsed = 0.0f;
    float g_lastClock = 0.0f;

    float CurveAt(float fraction) {
        for (size_t i = 1; i < std::size(kCurve); ++i) {
            if (fraction < kCurve[i].at) {
                const float t = (fraction - kCurve[i - 1].at) / (kCurve[i].at - kCurve[i - 1].at);
                return kCurve[i - 1].scale + t * (kCurve[i].scale - kCurve[i - 1].scale);
            }
        }
        return kCurve[std::size(kCurve) - 1].scale;
    }

    // Sets the time scale for this frame: the curve, held so one frame cannot pass the end.
    void SetScale(float seconds) {
        float scale = CurveAt(1.0f - g_toGo / g_total);
        if (seconds > 0.0f) {
            scale = std::min(scale, g_toGo / seconds);
        }
        Clock::SetScale(std::max(scale, g_savedScale));
    }

    // Puts the clock, sound, mix and input back, and lowers the watch when asked.
    void Stop(bool lower) {
        g_running = false;
        Clock::SetScale(g_savedScale);
        Wristwatch::Sound::Play(kSoundStop, kSoundType);
        Wristwatch::Sound::RemovePreset(kPreset);
        Wristwatch::Lua::Run(kUnlock);
        if (lower) {
            Raise::Lower();
        }
    }

    void Start(float minutes) {
        float scale = 0.0f;
        float now = 0.0f;
        if (!Clock::Scale(scale) || !Clock::Seconds(now) || !Wristwatch::Lua::Run(kLock)) {
            return;
        }
        g_savedScale = scale;
        g_total = g_toGo = minutes * 60.0f;
        g_elapsed = 0.0f;
        g_lastClock = now;
        g_pawn = Player::Pawn();
        g_running = true;
        Wristwatch::Sound::Play(kSoundStart, kSoundType);
        Wristwatch::Sound::ApplyPreset(kPreset);
        SetScale(0.0f);
    }

    // The minutes the dial is turned to, or 0 when the confirm is not one to act on.
    float DialMinutes(uint8_t* pawn) {
        const uint8_t* strategy = Raise::Strategy();
        if (strategy == nullptr || !Raise::Up() || !Raise::Ours() || !Player::Alive(pawn) ||
            Field<int32_t>(const_cast<uint8_t*>(strategy), kStrategyControlMode) != 1) {
            return 0.0f;
        }
        const float offset = Field<float>(const_cast<uint8_t*>(strategy), kStrategyOffset);
        return std::round(offset / kTurn * kMinutesInHalfDay);
    }

    bool Alerted(uint8_t* pawn) {
        float position[3];
        return Player::Position(pawn, position) && Wristwatch::Ai::Alerted(position, kAlertRadius);
    }
}

namespace Wristwatch::Skip {

bool Install() {
    g_enabled = Lua::Install() && Sound::Install() && Clock::Install() && Safehouse::Install() && Ai::Install();
    return g_enabled;
}

bool DialAllowed(uint8_t* pawn) {
    return g_enabled && pawn != nullptr && FastForward() && Safehouse::AnyUnlocked() && !Alerted(pawn);
}

void Tick(float seconds) {
    const bool confirmed = Raise::TakeConfirm();
    if (!g_enabled) {
        return;
    }
    uint8_t* pawn = Player::Pawn();
    if (!g_running) {
        if (confirmed && pawn != nullptr && !Alerted(pawn)) {
            const float minutes = DialMinutes(pawn);
            if (minutes >= 1.0f) {
                Start(minutes);
            }
        }
        return;
    }
    if (pawn != g_pawn) {
        Stop(false);
        return;
    }
    float now = 0.0f;
    if (!Player::Alive(pawn) || !Raise::Up() || !Clock::Seconds(now)) {
        Stop(true);
        return;
    }
    float passed = now - g_lastClock;
    if (passed < 0.0f) {
        passed += kSecondsInDay;
    }
    g_lastClock = now;
    g_toGo -= passed;
    g_elapsed += seconds;
    if (g_toGo <= 0.0f || g_elapsed >= kLimit) {
        Stop(true);
        return;
    }
    SetScale(seconds);
}

void Forget() {
    if (g_running) {
        Stop(false);
    }
}

bool Running() { return g_running; }

}
