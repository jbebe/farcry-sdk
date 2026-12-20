// Holding the breath. See breath.h.
#include "breath.h"

#include "ease.h"
#include "engine/memory.h"
#include "engine/sound.h"
#include "fcse_api.h"
#include "heart.h"
#include "tuning.h"

#include <algorithm>
#include <atomic>
#include <initializer_list>
#include <iterator>

namespace {
    // The keyboard's sprint, sent every frame the key is held, and its release.
    constexpr uint32_t kSprint = FCSE::Crc32("lock_sprint");
    constexpr uint32_t kSprintReleased = FCSE::Crc32("unlock_sprint");
    // Seconds without a sprint signal that count as let go, should the release be lost.
    constexpr float kLetGo = 0.5f;

    // Seconds the breath holds with the heart at rest, and the share of that a racing heart takes
    // off; seconds to get all of it back, and the share of it back before the next hold.
    constexpr float kLongest = 4.0f;
    constexpr float kRacingShorter = 0.5f;
    constexpr float kRecover = 3.0f;
    constexpr float kReady = 0.5f;
    // The sway left while held; the most past the breath's end, reached over kStrain seconds; and
    // the most while winded, which eases off as the breath comes back.
    constexpr float kHeld = 0.15f;
    constexpr float kStrained = 2.5f;
    constexpr float kStrain = 2.0f;
    constexpr float kWinded = 1.5f;
    // Seconds for the sway to follow.
    constexpr float kFollow = 0.25f;

    // The breath drawn as the hold begins and let out as it ends, weaker while stamina is above
    // kTired and stronger below: the layer's banks, written by data\breath.py, played as the
    // player's own voice.
    constexpr uint32_t kInhale = 0x00FB0000;
    constexpr uint32_t kTiredInhale = 0x00FB000E;
    constexpr uint32_t kExhale = 0x00FB001C;
    constexpr uint32_t kTiredExhale = 0x00FB0028;
    constexpr float kTired = 0.5f;
    constexpr int32_t kOnoPlayer = 6;

    // Seconds the focus takes to ease out, and seconds without an update after which it is gone: the
    // camera that updates it can be taken away, by a cutscene or a death.
    constexpr float kFocusOut = 0.5f;
    constexpr double kFocusLasts = 0.2;
    std::atomic<double> g_updatedAt{-1.0e9};

    std::atomic<bool> g_enabled{true};
    std::atomic<bool> g_focusEnabled{true};
    // Whether the player is aimed down iron sights alone, and how far focused.
    std::atomic<bool> g_irons{false};
    float g_focus = 0.0f;
    // Whether a shot ended the focus, until the sprint action is let go.
    bool g_shotEnded = false;
    // Whether the weapon in hand's breath can be held.
    std::atomic<bool> g_needed{false};
    float g_sinceSprint = kLetGo;
    // The share of the breath left to hold, and seconds strained against it after.
    float g_breath = 1.0f;
    float g_strain = 0.0f;
    float g_steadiness = 1.0f;
    // Whether sprint is held down the scope, whether the breath drawn for it is still in, and
    // whether it is held on after the breath ran out.
    bool g_holding = false;
    bool g_drawn = false;
    bool g_straining = false;

    // The heart beating, the layer's banks of the game's own beat from going down wounded: while the
    // breath is in, and down the scope of a gun that needs it, from loudest to faintest as the heart
    // settles from kLoudRacing to kSilentRacing, and not at all below.
    constexpr uint32_t kHeartbeat = 0x00FB0032;
    constexpr uint32_t kFaintHeartbeats[] = {0x00FB0035, 0x00FB0038, 0x00FB003B, 0x00FB003E,
                                             0x00FB0041};
    constexpr int kFaintSteps = static_cast<int>(std::size(kFaintHeartbeats));
    constexpr float kLoudRacing = 0.6f;
    constexpr float kSilentRacing = 0.1f;

    // Whether the sprint action focuses the view: down iron sights alone, with the focus on.
    bool Focusable() {
        return g_focusEnabled && g_irons;
    }

    // Whether the sprint action holds a breath: for a gun that needs it, with the hold on, or to focus.
    bool Holdable() {
        return (g_enabled && g_needed) || Focusable();
    }

    void Breathe(bool in, float stamina) {
        const bool tired = stamina < kTired;
        AimingOverhaul::Sound::Play(
            in ? (tired ? kTiredInhale : kInhale) : (tired ? kTiredExhale : kExhale), kOnoPlayer);
        g_drawn = in;
    }
}

void AimingOverhaul::Breath::OnSignal(uint32_t signal) {
    if (signal == kSprint) {
        g_sinceSprint = 0.0f;
    } else if (signal == kSprintReleased) {
        g_sinceSprint = kLetGo;
    }
}

void AimingOverhaul::Breath::FollowWeapon(uint8_t* weapon) {
    g_needed = EntityFlag(weapon, "AimingOverhaul.HoldBreath");
}

bool AimingOverhaul::Breath::Needed() {
    return g_needed;
}

void AimingOverhaul::Breath::Update(float seconds, bool aiming, float stamina) {
    for (uint32_t bank : {kInhale, kTiredInhale, kExhale, kTiredExhale, kHeartbeat}) {
        Sound::Hold(bank);
    }
    for (uint32_t bank : kFaintHeartbeats) {
        Sound::Hold(bank);
    }
    g_sinceSprint += seconds;
    // Back from a camera that was taken away: the focus it left is not picked up again.
    if (Now() - g_updatedAt > kFocusLasts) {
        g_focus = 0.0f;
        g_shotEnded = false;
    }
    g_updatedAt = Now();
    const bool focusable = Focusable();
    if (g_sinceSprint >= kLetGo) {
        g_shotEnded = false;
    }
    const bool holding =
        Holdable() && aiming && g_sinceSprint < kLetGo && !(focusable && g_shotEnded);
    // The breath is drawn as a hold begins, with at least kReady of it back, and let out when the
    // hold ends or the breath runs out, whichever comes first; held on past that, the hands strain.
    if (holding && !g_holding && g_breath >= kReady) {
        Breathe(true, stamina);
    } else if (g_drawn && (!holding || g_breath <= 0.0f)) {
        Breathe(false, stamina);
        g_straining = holding;
    }
    g_straining = g_straining && holding;
    g_holding = holding;
    // The heart is heard beating while the breath is held, and faintly down the scope while it
    // races, fading out as it settles.
    if (Heart::Beat()) {
        const float quiet = (kLoudRacing - Heart::Racing()) / (kLoudRacing - kSilentRacing);
        if (g_drawn) {
            Sound::Play(kHeartbeat, kOnoPlayer);
        } else if (g_needed && aiming && quiet < 1.0f) {
            const int step = std::clamp(static_cast<int>(quiet * kFaintSteps), 0, kFaintSteps - 1);
            Sound::Play(kFaintHeartbeats[step], kOnoPlayer);
        }
    }
    float target;
    if (g_drawn) {
        const float longest = kLongest * (1.0f - kRacingShorter * Heart::Racing());
        g_breath = (std::max)(g_breath - seconds / longest, 0.0f);
        target = kHeld;
    } else if (g_straining) {
        g_strain = (std::min)(g_strain + seconds, kStrain);
        target = 1.0f + (kStrained - 1.0f) * g_strain / kStrain;
    } else {
        g_strain = 0.0f;
        g_breath = (std::min)(g_breath + seconds / kRecover, 1.0f);
        target = 1.0f + (kWinded - 1.0f) * (1.0f - g_breath);
    }
    g_steadiness = Follow(g_steadiness, target, seconds, kFollow);
    // The view narrows and darkens over the focus time while the breath is held down the irons, and
    // lets go as it ends.
    const float goal = g_drawn && focusable ? 1.0f : 0.0f;
    const float time = goal > g_focus ? Tuning::Sights().focusTime : kFocusOut;
    g_focus = Approach(g_focus, goal, seconds / time);
}

void AimingOverhaul::Breath::OnShot() {
    if (Focusable() && g_sinceSprint < kLetGo) {
        g_shotEnded = true;
    }
}

void AimingOverhaul::Breath::SetIrons(bool aimed) {
    g_irons = aimed;
}

float AimingOverhaul::Breath::Focus() {
    return Now() - g_updatedAt > kFocusLasts ? 0.0f : Ease(g_focus);
}

void AimingOverhaul::Breath::Reset() {
    g_irons = false;
    g_focus = 0.0f;
    g_shotEnded = false;
}

float AimingOverhaul::Breath::FocusMagnification() {
    const Tuning::SightsLook& sights = Tuning::Sights();
    return 1.0f + ((std::max)(sights.focusZoom / sights.zoom, 1.0f) - 1.0f) * Focus();
}

void AimingOverhaul::Breath::SetFocusEnabled(bool enabled) {
    g_focusEnabled = enabled;
}

float AimingOverhaul::Breath::Steadiness() {
    return g_steadiness;
}

bool AimingOverhaul::Breath::Held() {
    return g_drawn;
}

bool AimingOverhaul::Breath::HoldsSprint() {
    return Holdable();
}

void AimingOverhaul::Breath::SetEnabled(bool enabled) {
    g_enabled = enabled;
}
