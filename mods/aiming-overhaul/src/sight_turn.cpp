// See sight_turn.h.
#include "sight_turn.h"

#include "ease.h"
#include "engine/aim.h"
#include "engine/memory.h"
#include "fcse_api.h"

namespace {
    // The line's pitch off the bore, in radians, positive turning the muzzle down, and its yaw, positive
    // to the right of the view.
    float g_pitch = 0.0f;
    float g_yaw = 0.0f;

    float Degrees(void* entity, const char* key) {
        float degrees = 0.0f;
        if (entity != nullptr) {
            FCSE::ApiPointer()->EntityData->GetFloat(entity, key, &degrees);
        }
        return degrees * AimingOverhaul::kDegree;
    }
}

void AimingOverhaul::SightTurn::Follow(uint8_t* weapon) {
    void* entity = EntityOf(weapon);
    g_pitch = Degrees(entity, "AimingOverhaul.SightPitch");
    g_yaw = Degrees(entity, "AimingOverhaul.SightYaw");
}

AimingOverhaul::Body::Offset AimingOverhaul::SightTurn::Posed() {
    return Body::AboutEye(-g_pitch * Aim::Raised(), g_yaw * Aim::Raised());
}
