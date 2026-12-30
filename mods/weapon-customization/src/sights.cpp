// The sight of the player's gun in hand. See sights.h.
#include "sights.h"

#include "engine/aim.h"
#include "engine/player.h"
#include "fcse_api.h"
#include "gun_types.h"
#include "parts.h"
#include "setup.h"
#include "sights_window.h"

#include <string>

namespace {
    using namespace WeaponCustomization;
    using GunTypes::Bloc;
    using GunTypes::Sight;

    // The prefix of the keys the model build writes on each gun, and of the ones Aiming Overhaul reads.
    constexpr const char* kWeaponPrefix = "WeaponCustomization.";
    constexpr const char* kAimingPrefix = "AimingOverhaul.";

    // The data the model build writes on each gun, metres in the gun's model space.
    constexpr const char* kIronsUp = "WeaponCustomization.IronsUp";
    constexpr const char* kIronsRight = "WeaponCustomization.IronsRight";
    constexpr const char* kHoloUp = "WeaponCustomization.HoloUp";
    constexpr const char* kWindowParts[] = {"X", "Y", "Z", "HalfWidth", "HalfHeight"};
    constexpr const char* kOcularParts[] = {"X", "Y", "Z", "Radius"};

    // Aiming Overhaul's keys, after its prefix: the ones a sight sets on the gun's instance, all
    // removed first, and the laser's: on, green on a Soviet gun, and the emitter's place copied from the
    // gun's data.
    constexpr const char* kSightKeys[] = {
        "HoldBreath",   "Holo",       "HoloWindow.X", "HoloWindow.Y", "HoloWindow.Z",  "HoloWindow.HalfWidth",
        "HoloWindow.HalfHeight",      "ScopeReticle", "ScopeReticleLit", "ScopeOcularX", "ScopeOcularY",
        "ScopeOcularZ", "ScopeOcularRadius",          "SightPitch",   "SightYaw",   "ScopeFree",
        "ScopeBorrowed", "ScopeTintR",   "ScopeTintG", "ScopeTintB",
    };
    constexpr const char* kLaserKeys[] = {"Laser", "LaserGreen", "LaserX", "LaserY", "LaserZ"};

    // The tilt and the turn, in degrees, of a gun's iron sights, for the guns whose sights sit on a line off the view.
    constexpr const char* kIronsPitch = "WeaponCustomization.IronsPitch";
    constexpr const char* kIronsYaw = "WeaponCustomization.IronsYaw";

    // The holographic sight's reticle by bloc, Nato's red and Soviet's green, images under bin\plugins.
    constexpr const char* kHoloReticle[] = {"aiming-overhaul\\reticles\\red-dot.png",
                                            "weapon-customization\\reticles\\green-dot.png"};

    // The AR-16's scope borrowed by another gun: its lit reticle and its glass's tint as Aiming Overhaul's
    // data gives them to the AR-16, and the archetype whose field of view it is aimed with. The lens is
    // where the host's own data puts it.
    constexpr const char* kAr16Reticle = "aiming-overhaul\\reticles\\holosight.png";
    constexpr float kAr16Tint[3] = {0.80f, 0.95f, 0.78f};
    constexpr const char* kAr16Archetype = "weapons.Primary.M16";

    // The eye's offset from the stock aim down the irons or the holo.
    struct EyeOffset {
        float right;
        float rise;
    };

    // A value the mod holds on the player's sights in place of the gun's own: `value` is set every frame
    // while it is above 0, and once it is 0 again the gun's own is put back, once.
    struct Forced {
        float value = 0.0f;
        bool set = false;

        template <class Own, class Put>
        void Follow(Own own, Put put) {
            if (value > 0.0f) {
                put(value);
                set = true;
            } else if (set) {
                set = false;
                if (const float gun = own(); gun > 0.0f) {
                    put(gun);
                }
            }
        }
    };

    // The eye's offset, the field of view the sight is aimed with and the raise time of the irons of a gun whose
    // own sight is a scope's; 0 for the gun's own, set when the sight is.
    EyeOffset g_eye = {0.0f, 0.0f};
    Forced g_fov;
    Forced g_raise;

    const FCSE_EntityDataAPI* Data() { return FCSE::ApiPointer()->EntityData; }

    float Float(void* entity, const char* key) {
        float value = 0.0f;
        Data()->GetFloat(entity, key, &value);
        return value;
    }

    std::string AimingKey(const std::string& name) { return kAimingPrefix + name; }

    template <size_t N>
    void RemoveKeys(void* entity, const char* const (&names)[N]) {
        for (const char* name : names) {
            Data()->Remove(entity, AimingKey(name).c_str());
        }
    }

    // Copies the float WeaponCustomization.`name` of the gun to AimingOverhaul.`name`, when it has one.
    void CopyFloat(void* entity, const std::string& name) {
        float value = 0.0f;
        if (Data()->GetFloat(entity, (kWeaponPrefix + name).c_str(), &value)) {
            Data()->SetFloat(entity, AimingKey(name).c_str(), value);
        }
    }

    void SetWindow(void* entity) {
        for (const char* part : kWindowParts) {
            CopyFloat(entity, std::string("HoloWindow.") + part);
        }
    }

    void SetIronsAngles(void* entity) {
        const float pitch = Float(entity, kIronsPitch);
        if (pitch != 0.0f) {
            Data()->SetFloat(entity, AimingKey("SightPitch").c_str(), pitch);
        }
        const float yaw = Float(entity, kIronsYaw);
        if (yaw != 0.0f) {
            Data()->SetFloat(entity, AimingKey("SightYaw").c_str(), yaw);
        }
    }

    void SetLaser(void* entity, bool on, Bloc bloc) {
        RemoveKeys(entity, kLaserKeys);
        if (!on) {
            return;
        }
        Data()->SetInt(entity, "AimingOverhaul.Laser", 1);
        if (bloc == Bloc::Soviet) {
            Data()->SetInt(entity, "AimingOverhaul.LaserGreen", 1);
        }
        for (const char* axis : {"X", "Y", "Z"}) {
            CopyFloat(entity, std::string("Laser") + axis);
        }
    }

    void SetKeys(void* entity, Sight sight, Bloc bloc) {
        RemoveKeys(entity, kSightKeys);
        switch (sight) {
        case Sight::Irons:
            Data()->SetInt(entity, "AimingOverhaul.HoldBreath", 0);
            SetIronsAngles(entity);
            break;
        case Sight::Holo:
            Data()->SetInt(entity, "AimingOverhaul.HoldBreath", 0);
            Data()->SetInt(entity, "AimingOverhaul.Holo", 1);
            SetWindow(entity);
            Data()->SetString(entity, "AimingOverhaul.ScopeReticle",
                                kHoloReticle[static_cast<size_t>(bloc)]);
            Data()->SetInt(entity, "AimingOverhaul.ScopeReticleLit", 1);
            break;
        case Sight::Ar16Scope:
            Data()->SetString(entity, "AimingOverhaul.ScopeReticle", kAr16Reticle);
            Data()->SetInt(entity, "AimingOverhaul.ScopeReticleLit", 1);
            for (const char* part : kOcularParts) {
                CopyFloat(entity, std::string("ScopeOcular") + part);
            }
            // The AR-16's scope on another gun keeps that gun's own movement.
            Data()->SetInt(entity, "AimingOverhaul.ScopeFree", 1);
            Data()->SetInt(entity, "AimingOverhaul.ScopeBorrowed", 1);
            Data()->SetFloat(entity, "AimingOverhaul.ScopeTintR", kAr16Tint[0]);
            Data()->SetFloat(entity, "AimingOverhaul.ScopeTintG", kAr16Tint[1]);
            Data()->SetFloat(entity, "AimingOverhaul.ScopeTintB", kAr16Tint[2]);
            break;
        case Sight::OwnScope:
            break;
        }
    }

    // The eye's rise down the irons or the holo; down a scope Aiming Overhaul places the eye itself.
    float RiseFor(void* entity, Sight sight) {
        const float irons = Float(entity, kIronsUp);
        switch (sight) {
        case Sight::Holo:
            return irons + Float(entity, kHoloUp);
        case Sight::Irons:
            return irons;
        default:
            return 0.0f;
        }
    }

    // The archetype whose field of view `sight` is aimed with, or null for the gun's own.
    const char* FovDonor(const GunTypes::GunType& type, Sight sight) {
        if (sight == Sight::Ar16Scope) {
            return kAr16Archetype;
        }
        return sight == Sight::OwnScope ? nullptr : type.fovDonor;
    }
}

namespace WeaponCustomization::Sights {

void Apply(void* weapon) {
    SightsWindow::Clear();
    const GunTypes::GunType* type = Setup::Type();
    if (type == nullptr || (type->sightCount == 0 && !GunTypes::TakesLaser(*type))) {
        return;
    }
    void* entity = Data()->EntityOf(weapon);
    const Setup::Look look = Setup::InHand();
    if (type->sightCount > 0) {
        const Sight sight = look.sight;
        SetKeys(entity, sight, type->bloc);
        g_eye = {sight == Sight::Irons ? Float(entity, kIronsRight) : 0.0f, RiseFor(entity, sight)};
        if (!GunTypes::IsScope(sight)) {
            const bool irons = sight == Sight::Irons;
            SightsWindow::Publish(*type, sight, g_eye.right, g_eye.rise, Float(entity, kIronsUp),
                                  irons ? Float(entity, kIronsPitch) : 0.0f,
                                  irons ? Float(entity, kIronsYaw) : 0.0f);
        }
        const char* donor = FovDonor(*type, sight);
        g_fov.value = donor != nullptr ? Aim::FieldOfView(donor) : 0.0f;
        g_raise.value =
            sight == Sight::Irons && type->raiseDonor != nullptr ? Aim::TransitionTime(type->raiseDonor) : 0.0f;
    }
    SetLaser(entity, look.laser, type->bloc);
    Parts::Reapply(weapon);
    FCSE::ApiPointer()->Send("AimingOverhaul.GunChanged", nullptr, 0);
}

void Forget() {
    g_fov = Forced();
    g_raise = Forced();
}

void Follow(void* weapon) {
    const GunTypes::GunType* type = Setup::Type();
    if (type == nullptr || type->sightCount == 0) {
        return;
    }
    const Sight sight = Setup::InHand().sight;
    const bool scope = GunTypes::IsScope(sight);
    Aim::SetScopePicture(weapon, scope);
    // Down a scope Aiming Overhaul settles the eye behind its lens itself.
    if (!scope) {
        EyeOffset eye = g_eye;
        SightsWindow::Follow(Data()->EntityOf(weapon), eye.right, eye.rise);
        Aim::SetEye(weapon, eye.right, eye.rise);
    }
    // Every frame, as the engine sets both only when the gun is drawn.
    if (uint8_t* pawnData = Player::PawnData()) {
        g_fov.Follow([&] { return Aim::FieldOfView(weapon); },
                     [&](float radians) { Aim::SetSightsFieldOfView(pawnData, radians); });
        g_raise.Follow([&] { return Aim::TransitionTime(weapon); },
                       [&](float seconds) { Aim::SetSightsTransitionTime(pawnData, seconds); });
    }
}

}
