// Every gun held where its tuning puts it. See place.h.
#include "place.h"

#include "ease.h"
#include "engine/aim.h"
#include "eyepiece.h"
#include "scopes.h"
#include "tuning.h"

#include <atomic>

namespace {
    // Metres a second the place's own values move at most toward a new gun's or sight's, so a gun drawn
    // after another comes up where it belongs without a jump; the gun follows the raise itself.
    constexpr float kMostSpeed = 1.0f;

    std::atomic<bool> g_enabled{true};
    // The hip's place and the sight's, toward the eye and up, as they are now, and where the gun and
    // arms are between them.
    float g_hipCloser = 0.0f;
    float g_hipUp = 0.0f;
    float g_sightCloser = 0.0f;
    float g_sightUp = 0.0f;
}

void AimingOverhaul::Place::Update(float seconds, bool carried) {
    const Tuning::Values& held = Tuning::InHand();
    // Down a scope's lens the arms are held to the scope and the eye settles behind the lens instead;
    // a holo is on top of the irons' place.
    float closer = held.ironsCloser;
    float up = held.ironsUp;
    const Scopes::Scope* scope = Scopes::InHand();
    if (Eyepiece::LensCarried()) {
        closer = up = 0.0f;
    } else if (scope != nullptr && scope->holo) {
        closer += held.holoCloser;
        up += held.holoUp;
    }
    const float step = kMostSpeed * seconds;
    const bool placed = g_enabled && carried;
    g_hipCloser = Approach(g_hipCloser, placed ? held.hipCloser : 0.0f, step);
    g_hipUp = Approach(g_hipUp, placed ? held.hipUp : 0.0f, step);
    g_sightCloser = Approach(g_sightCloser, placed ? closer : 0.0f, step);
    g_sightUp = Approach(g_sightUp, placed ? up : 0.0f, step);
}

AimingOverhaul::Body::Offset AimingOverhaul::Place::Posed() {
    // From the hip's place to the sight's in one motion, with the engine's own raise.
    const float raised = Aim::Raised();
    const float closer = g_hipCloser * (1.0f - raised) + g_sightCloser * raised;
    const float up = g_hipUp * (1.0f - raised) + g_sightUp * raised;
    return {0.0f, 0.0f, 0.0f, 0.0f, -closer, up};
}

void AimingOverhaul::Place::SetEnabled(bool enabled) {
    g_enabled = enabled;
}
