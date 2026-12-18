// The sight of the player's gun in hand. See sights.h.
#include "sights.h"

#include "engine/aim.h"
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
        "ScopeOcularZ", "ScopeOcularRadius",          "SightPitch",   "ScopeFree",
    };
    constexpr const char* kLaserKeys[] = {"Laser", "LaserGreen", "LaserX", "LaserY", "LaserZ"};

    // The tilt in degrees of a gun's iron sights, for the guns whose sights sit on a tilted line.
    constexpr const char* kIronsPitch = "WeaponCustomization.IronsPitch";

    // The holographic sight's reticle by bloc, Nato's red and Soviet's green, images under bin\plugins.
    constexpr const char* kHoloReticle[] = {"aiming-overhaul\\reticles\\red-dot.png",
                                            "weapon-customization\\reticles\\green-dot.png"};

    // A scope borrowed from another gun: its reticle as Aiming Overhaul's data gives it to that gun,
    // whether it is lit, and the archetype whose field of view it is aimed with. The lens is where the
    // host's own data puts it.
    struct Borrowed {
        const char* reticle;
        bool lit;
        const char* archetype;
    };
    constexpr Borrowed kAr16Scope = {"aiming-overhaul\\reticles\\holosight.png", true, "weapons.Primary.M16"};
    constexpr Borrowed kPsoScope = {"aiming-overhaul\\reticles\\pso.png", false, "weapons.Primary.Dragunov"};

    const Borrowed* BorrowedFor(Sight sight) {
        return sight == Sight::Ar16Scope ? &kAr16Scope : sight == Sight::PsoScope ? &kPsoScope : nullptr;
    }

    // The eye's offset from the stock aim down the irons or the holo.
    struct EyeOffset {
        float right;
        float rise;
    };

    // The eye's offset and the field of view the sight is aimed with, 0 for the gun's own, set when the sight is.
    EyeOffset g_eye = {0.0f, 0.0f};
    float g_fov = 0.0f;
    bool g_fovForced = false;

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

    void SetIronsPitch(void* entity) {
        const float pitch = Float(entity, kIronsPitch);
        if (pitch != 0.0f) {
            Data()->SetFloat(entity, AimingKey("SightPitch").c_str(), pitch);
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
            SetIronsPitch(entity);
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
        case Sight::PsoScope: {
            const Borrowed& scope = *BorrowedFor(sight);
            Data()->SetString(entity, "AimingOverhaul.ScopeReticle", scope.reticle);
            Data()->SetInt(entity, "AimingOverhaul.ScopeReticleLit", scope.lit ? 1 : 0);
            for (const char* part : kOcularParts) {
                CopyFloat(entity, std::string("ScopeOcular") + part);
            }
            // The AR-16's scope on another gun keeps that gun's own movement.
            if (sight == Sight::Ar16Scope) {
                Data()->SetInt(entity, "AimingOverhaul.ScopeFree", 1);
            }
            break;
        }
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
        if (const Borrowed* scope = BorrowedFor(sight)) {
            return scope->archetype;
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
    if (type->sightCount > 0) {
        const Sight sight = Setup::SightOf(*type);
        SetKeys(entity, sight, type->bloc);
        g_eye = {sight == Sight::Irons ? Float(entity, kIronsRight) : 0.0f, RiseFor(entity, sight)};
        if (!GunTypes::IsScope(sight)) {
            SightsWindow::Publish(*type, sight, g_eye.right, g_eye.rise, Float(entity, kIronsUp),
                                  sight == Sight::Irons ? Float(entity, kIronsPitch) : 0.0f);
        }
        const char* donor = FovDonor(*type, sight);
        g_fov = donor != nullptr ? Aim::FieldOfView(donor) : 0.0f;
    }
    SetLaser(entity, Setup::LaserOn(*type), type->bloc);
    Parts::Reapply(weapon);
    FCSE::ApiPointer()->Send("AimingOverhaul.GunChanged", nullptr, 0);
}

void Follow(void* weapon) {
    const GunTypes::GunType* type = Setup::Type();
    if (type == nullptr || type->sightCount == 0) {
        return;
    }
    const Sight sight = Setup::SightOf(*type);
    const bool scope = GunTypes::IsScope(sight);
    Aim::SetScopePicture(weapon, scope);
    // Down a scope Aiming Overhaul settles the eye behind its lens itself.
    if (!scope) {
        EyeOffset eye = g_eye;
        SightsWindow::Follow(Data()->EntityOf(weapon), eye.right, eye.rise);
        Aim::SetEye(weapon, eye.right, eye.rise);
    }
    if (g_fov > 0.0f) {
        Aim::SetSightsFieldOfView(g_fov);
        g_fovForced = true;
    } else if (g_fovForced) {
        g_fovForced = false;
        if (const float own = Aim::FieldOfView(weapon); own > 0.0f) {
            Aim::SetSightsFieldOfView(own);
        }
    }
}

}
