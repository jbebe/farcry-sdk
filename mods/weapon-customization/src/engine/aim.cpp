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

    // A field of view the engine could have read from a gun's data.
    float Plausible(float radians) { return radians > 0.05f && radians < 3.2f ? radians : 0.0f; }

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
    const auto* impl = Field<const uint8_t*>(weapon, Dunia::CWeapon::kImplementation);
    const auto* common = impl != nullptr ? Field<const uint8_t*>(impl, Impl::kProperties) : nullptr;
    return common != nullptr ? Plausible(Field<float>(common, Common::kIronsightFOV)) : 0.0f;
}

float FieldOfView(const char* archetype) {
    const uint8_t* properties = Dunia::CWeaponsPropertiesRepository::Load(archetype);
    const uint8_t* common = properties != nullptr ? properties + Dunia::CWeaponProperties::kCommon : nullptr;
    const float fov = common != nullptr ? Plausible(Field<float>(common, Common::kIronsightFOV)) : 0.0f;
    if (fov == 0.0f && g_logged.insert(archetype).second) {
        FCSE::Logf("sights: the iron-sight field of view of %s could not be read - its sights keep the gun's own",
                   archetype);
    }
    return fov;
}

void SetSightsFieldOfView(float radians) {
    if (uint8_t* data = Player::PawnData()) {
        Field<float>(data, Dunia::CPawn::kIronsightFieldOfView) = radians;
    }
}

}
