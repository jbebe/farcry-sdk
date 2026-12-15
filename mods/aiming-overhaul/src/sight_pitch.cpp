// See sight_pitch.h.
#include "sight_pitch.h"

#include "ease.h"
#include "engine/aim.h"
#include "engine/memory.h"
#include "fcse_api.h"

namespace {
    // The line's pitch off the bore, in radians, positive turning the muzzle down.
    float g_pitch = 0.0f;
}

void AimingOverhaul::SightPitch::Follow(uint8_t* weapon) {
    void* entity = EntityOf(weapon);
    float degrees = 0.0f;
    if (entity != nullptr) {
        FCSE::ApiPointer()->EntityData->GetFloat(entity, "AimingOverhaul.SightPitch", &degrees);
    }
    g_pitch = degrees * kDegree;
}

AimingOverhaul::Body::Offset AimingOverhaul::SightPitch::Posed() {
    return Body::AboutEye(-g_pitch * Aim::Settled());
}
