// See stance_dip.h.
#include "stance_dip.h"

#include "ease.h"
#include "engine/pawn.h"
#include "tuning.h"

namespace {
    using AimingOverhaul::kDegree;
    // A crouch dips the gun and tips it down, a stand lifts it a little, settling in about 0.4 s.
    constexpr float kCrouchDip = -0.015f;
    constexpr float kCrouchPitch = -0.5f * kDegree;
    constexpr float kStandDip = 0.006f;
    constexpr float kStandPitch = 0.2f * kDegree;
    constexpr float kOmega = 14.5f;

    AimingOverhaul::Spring g_up;
    AimingOverhaul::Spring g_pitch;

    // How the pawn last stood.
    uint8_t* g_pawn = nullptr;
    bool g_crouched = false;
}

void AimingOverhaul::StanceDip::Update(uint8_t* pawn, float seconds, bool carried) {
    if (seconds <= 0.0f) {
        return;
    }
    const bool crouched = Pawn::Crouched(pawn);
    if (pawn == g_pawn && carried && crouched != g_crouched) {
        const float share = Tuning::Moving().stanceSway;
        g_up.Strike((crouched ? kCrouchDip : kStandDip) * share, kOmega);
        g_pitch.Strike((crouched ? kCrouchPitch : kStandPitch) * share, kOmega);
    }
    g_crouched = crouched;
    g_pawn = pawn;
    g_up.Settle(kOmega, seconds);
    g_pitch.Settle(kOmega, seconds);
}

AimingOverhaul::Body::Offset AimingOverhaul::StanceDip::Posed() {
    return {0.0f, g_pitch.x, 0.0f, 0.0f, 0.0f, g_up.x};
}
