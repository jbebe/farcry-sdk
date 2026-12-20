// What a gun and the player's pawn hold that decides how the gun is aimed.
#include "engine/aim.h"

#include "dunia/inventory.h"
#include "dunia/player.h"
#include "engine/player.h"
#include "fcse_api.h"

#include <set>
#include <string>

namespace {
    namespace Impl = Dunia::SWeaponImpl;
    namespace Common = Dunia::CWeaponPropertiesCommon;
    using Dunia::Field;

    // What the engine could have read from a gun's data: a field of view in radians, a transition time in seconds.
    constexpr float kFieldOfViewRange[] = {0.05f, 3.2f};
    constexpr float kTransitionTimeRange[] = {0.01f, 5.0f};

    // The float at `offset` of a gun's common properties, or 0 when it is missing or outside `range`.
    float Read(const uint8_t* common, ptrdiff_t offset, const float (&range)[2]) {
        const float value = common != nullptr ? Field<float>(common, offset) : 0.0f;
        return value > range[0] && value < range[1] ? value : 0.0f;
    }

    const uint8_t* CommonOf(const void* weapon) {
        const auto* impl = Field<const uint8_t*>(weapon, Dunia::CWeapon::kImplementation);
        return impl != nullptr ? Field<const uint8_t*>(impl, Impl::kProperties) : nullptr;
    }

    const uint8_t* CommonOf(const char* archetype) {
        const uint8_t* properties = Dunia::CWeaponsPropertiesRepository::Load(archetype);
        return properties != nullptr ? properties + Dunia::CWeaponProperties::kCommon : nullptr;
    }

    std::set<std::string> g_logged;
}

namespace WeaponCustomization::Aim {

void SetScopePicture(void* weapon, bool on) {
    Field<uint8_t>(weapon, Dunia::CFCXWeapon::kUseHiResScope) = on ? 1 : 0;
}

void SetEye(void* weapon, float right, float rise) {
    auto* impl = Field<uint8_t*>(weapon, Dunia::CWeapon::kImplementation);
    if (impl != nullptr) {
        Field<float>(impl, Impl::kCameraOffsetIronsight) = right;
        Field<float>(impl, Impl::kCameraOffsetIronsight + 4) = 0.0f;
        Field<float>(impl, Impl::kCameraOffsetIronsight + 8) = rise;
    }
}

float FieldOfView(const void* weapon) {
    return Read(CommonOf(weapon), Common::kIronsightFOV, kFieldOfViewRange);
}

float FieldOfView(const char* archetype) {
    const float fov = Read(CommonOf(archetype), Common::kIronsightFOV, kFieldOfViewRange);
    if (fov == 0.0f && g_logged.insert(archetype).second) {
        FCSE::Logf("sights: the iron-sight field of view of %s could not be read - its sights keep the gun's own",
                   archetype);
    }
    return fov;
}

void SetSightsFieldOfView(uint8_t* pawnData, float radians) {
    Field<float>(pawnData, Dunia::CPawn::kIronsightFieldOfView) = radians;
}

float TransitionTime(const void* weapon) {
    return Read(CommonOf(weapon), Common::kIronsightTransitionTime, kTransitionTimeRange);
}

float TransitionTime(const char* archetype) {
    return Read(CommonOf(archetype), Common::kIronsightTransitionTime, kTransitionTimeRange);
}

void SetSightsTransitionTime(uint8_t* pawnData, float seconds) {
    Field<float>(pawnData, Dunia::CPawn::kIronsightTransitionTime) = seconds;
}

}
