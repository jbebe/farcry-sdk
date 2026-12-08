// The player's protection while the day's clock runs fast: ignored by the AI, and unhurt.
#include "protect.h"

#include "engine/clock.h"
#include "engine/profile.h"

#include <cstdint>

namespace {
    // The time scale above which the clock counts as run fast, as a sleep or a skip does.
    constexpr float kFastScale = 100.0f;

    bool g_enabled = false;
    bool g_active = false;
    int32_t g_savedIgnore = 0;
    int32_t g_savedGod = 0;

    void Restore() {
        if (g_active) {
            Wristwatch::Profile::SetIgnorePlayer(g_savedIgnore);
            Wristwatch::Profile::SetGodMode(g_savedGod);
            g_active = false;
        }
    }
}

namespace Wristwatch::Protect {

bool Install() {
    g_enabled = Clock::Install() && Profile::Install();
    return g_enabled;
}

void Tick() {
    if (!g_enabled) {
        return;
    }
    float scale = 0.0f;
    if (!Clock::Scale(scale) || scale <= kFastScale || !Profile::Ready()) {
        Restore();
        return;
    }
    if (!g_active) {
        g_savedIgnore = Profile::IgnorePlayer();
        g_savedGod = Profile::GodMode();
        g_active = true;
    }
    Profile::SetIgnorePlayer(1);
    Profile::SetGodMode(1);
}

void Forget() { Restore(); }

}
