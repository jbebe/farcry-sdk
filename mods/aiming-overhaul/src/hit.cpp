// A hit on the player. See hit.h.
#include "hit.h"

#include "breath.h"
#include "ease.h"
#include "engine/aim.h"
#include "engine/frame.h"
#include "engine/plain_copy.h"
#include "engine/screen_draw.h"
#include "engine/shader.h"
#include "tuning.h"

#include "hit_ps.h"

#include <algorithm>
#include <atomic>
#include <mutex>

namespace {
    using AimingOverhaul::Now;
    using AimingOverhaul::Pulse;
    using AimingOverhaul::Through;

    // A hit's strength runs from kWeakest for a graze up to one for a hit taking kHardest of the
    // player's health or more.
    constexpr float kWeakest = 0.4f;
    constexpr float kHardest = 0.5f;
    // Hits closer together than this, in seconds, are one, their health lost added up: a shotgun's
    // pellets.
    constexpr double kTogether = 0.15;
    // A hit not yet seen on foot this many seconds after it, as from a vehicle, never punches.
    constexpr double kStale = 0.25;
    // A hit darkens over kDarken seconds. The edges start to clear kDarkHold after it, the whole
    // view kDimHold after it.
    constexpr float kDarken = 0.12f;
    constexpr float kDarkHold = 0.5f;
    constexpr float kDimHold = 0.15f;
    // The second image is kDouble of the view from a head hit on, and lies kDoubleDown of its
    // distance across below the first.
    constexpr float kDouble = 0.5f;
    constexpr float kDoubleDown = 0.35f;
    // The screen height the double image's distance is given for.
    constexpr float kApartLines = 1080.0f;
    constexpr double kNever = -1e9;

    // The last hit, when and how much health it took, and when the head was last hit.
    struct Hits {
        double at = kNever;
        float lost = 0.0f;
        double headAt = kNever;
    };

    // The hits as they stand, and as they stood before the latest hit started.
    struct Seen {
        Hits latest;
        Hits before;
    };

    std::atomic<bool> g_enabled{true};
    std::mutex g_lock;
    Seen g_seen;

    // On the game thread: the punch, and the hit it last struck for and how hard.
    AimingOverhaul::Spring g_punch;
    double g_struckAt = kNever;
    float g_struckPeak = 0.0f;

    // HitPS's constants: the double image, then the darkening.
    constexpr UINT kConstants = 3;
    // How far out from the middle focusing darkens from, as a share of the way to a corner: about a
    // third of the screen in from its edges, with a soft inner edge.
    constexpr float kFocusStart = 0.45f;
    AimingOverhaul::PixelShader g_shader{"hit", g_hitPixelShader};

    Seen Latest() {
        const std::lock_guard<std::mutex> lock(g_lock);
        return g_seen;
    }

    float Strength(float lost) {
        return kWeakest + (1.0f - kWeakest) * (std::min)(lost / kHardest, 1.0f);
    }

    // How dark `hits` make what clears from `hold` seconds and is gone by `gone`, nought to one: a
    // head hit as the hardest body hit.
    float Darkness(const Hits& hits, double now, float hold, float gone) {
        return (std::max)(Strength(hits.lost) * Pulse(now - hits.at, kDarken, hold, gone),
                          Pulse(now - hits.headAt, kDarken, hold, gone));
    }

    // The same over the latest hit and the one before it, which has risen in full by the time
    // another can start, so a new hit darkens from where the view already is.
    float Darkness(const Seen& seen, double now, float hold, float gone) {
        return (std::max)(Darkness(seen.latest, now, hold, gone),
                          Darkness(seen.before, now, hold, gone));
    }

    void Take(AimingOverhaul::Hit::Where where, float lost) {
        if (!g_enabled) {
            return;
        }
        const std::lock_guard<std::mutex> lock(g_lock);
        const double now = Now();
        const Hits was = g_seen.latest;
        Hits& hits = g_seen.latest;
        if (where == AimingOverhaul::Hit::Where::kHead && now - hits.headAt >= kTogether) {
            hits.headAt = now;
        }
        if (now - hits.at < kTogether) {
            hits.lost += lost;
        } else {
            hits.at = now;
            hits.lost = lost;
        }
        if (hits.at != was.at || hits.headAt != was.headAt) {
            g_seen.before = was;
        }
    }
}

void AimingOverhaul::Hit::OnHit(bool head, float lost) {
    Take(head ? Where::kHead : Where::kBody, lost);
}

void AimingOverhaul::Hit::Try(Where where) {
    Take(where, kHardest);
}

AimingOverhaul::Hit::Punch AimingOverhaul::Hit::Update(float seconds) {
    const Hits hits = Latest().latest;
    const Tuning::HitLook& look = Tuning::BeingHit();
    const double now = Now();
    const float peak = Strength(hits.lost);
    const float omega = 1.0f / look.peak;
    if (hits.at != g_struckAt) {
        g_struckAt = hits.at;
        g_struckPeak = now - hits.at < kStale ? 0.0f : peak;
    }
    // Pellets after the first punch only as much harder as they make it.
    if (hits.at != kNever && peak > g_struckPeak) {
        g_punch.Strike(peak - g_struckPeak, omega);
        g_struckPeak = peak;
    }
    g_punch.Settle(omega, seconds);
    const float punch = (1.0f - Aim::Scoped()) * g_punch.x;
    return {punch * look.back, -punch * look.down * kDegree};
}

void AimingOverhaul::Hit::OnComposite(IDirect3DDevice9* device, IDirect3DSurface9* frame) {
    // The edges also darken as the eyes focus down the iron sights, hit or not.
    const float focused = Breath::Focus() * Tuning::Sights().focusDarkness;
    if (!g_enabled && focused <= 0.0f) {
        return;
    }
    Seen seen = {};
    const Tuning::HitLook& look = Tuning::BeingHit();
    const double now = Now();
    float vignette = 0.0f;
    float dim = 0.0f;
    float seenDouble = 0.0f;
    if (g_enabled) {
        seen = Latest();
        vignette = look.vignette * Darkness(seen, now, kDarkHold, look.vignetteGone);
        dim = look.dim * Darkness(seen, now, kDimHold, look.dimGone);
        seenDouble = kDouble * (1.0f - Through(now - seen.latest.headAt, look.doubleGone));
    }
    IDirect3DPixelShader9* shader =
        vignette > 0.0f || dim > 0.0f || seenDouble > 0.0f || focused > 0.0f ? g_shader.Get(device) : nullptr;
    if (shader == nullptr) {
        return;
    }
    IDirect3DTexture9* copy = seenDouble > 0.0f ? FrameCopy().Take(device, frame) : nullptr;
    const float width = static_cast<float>(Frame::Width());
    const float height = static_cast<float>(Frame::Height());
    const float apart = look.apart * height / kApartLines;
    const float constants[kConstants * 4] = {
        apart / width, kDoubleDown * apart / height, copy != nullptr ? seenDouble : 0.0f, 0.0f,
        vignette,      1.0f - look.reach,            dim,                                 0.0f,
        focused,       kFocusStart,                  0.0f,                                0.0f,
    };

    // The second image by its share, and the dark over both.
    ScreenDraw draw(device, 0, kConstants);
    draw.Premultiplied();
    device->SetPixelShaderConstantF(0, constants, kConstants);
    device->SetTexture(0, copy);
    draw.Linear(0);
    device->SetPixelShader(shader);
    draw.Quad(0.0f, 0.0f, width, height);
}

void AimingOverhaul::Hit::ReleaseDeviceObjects() {
    g_shader.Release();
}

void AimingOverhaul::Hit::SetEnabled(bool enabled) {
    g_enabled = enabled;
}
