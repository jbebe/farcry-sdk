// Aiming Overhaul - how aiming and shooting look. See README.md.
#include "blur.h"
#include "body.h"
#include "breath.h"
#include "cartridge.h"
#include "dirt.h"
#include "devtools_api.h"
#include "engine/aim.h"
#include "engine/damage.h"
#include "engine/device_reset.h"
#include "engine/fire.h"
#include "engine/frame.h"
#include "engine/impact.h"
#include "engine/input.h"
#include "engine/kick.h"
#include "engine/look.h"
#include "engine/pawn.h"
#include "engine/plain_copy.h"
#include "engine/ray.h"
#include "engine/second_view.h"
#include "engine/shot.h"
#include "engine/skeleton.h"
#include "engine/sound.h"
#include "engine/sprint.h"
#include "engine/weapon_draws.h"
#include "eyepiece.h"
#include "fcse_api.h"
#include "health.h"
#include "heart.h"
#include "hit.h"
#include "inertia.h"
#include "lean.h"
#include "manual.h"
#include "ready.h"
#include "recoil.h"
#include "scope_shadow.h"
#include "scopes.h"
#include "shot_shake.h"
#include "stance.h"
#include "streak.h"
#include "surroundings.h"
#include "sway.h"
#include "tracers.h"
#include "tuning.h"
#include "wall.h"
#include "weight.h"

#include <windows.h>

#include <algorithm>
#include <iterator>
#include <string_view>

namespace {
    void OnDeviceRelease() {
        AimingOverhaul::Blur::ReleaseDeviceObjects();
        AimingOverhaul::Dirt::ReleaseDeviceObjects();
        AimingOverhaul::Eyepiece::ReleaseDeviceObjects();
        AimingOverhaul::FrameCopy().Release();
        AimingOverhaul::Health::ReleaseDeviceObjects();
        AimingOverhaul::Hit::ReleaseDeviceObjects();
        AimingOverhaul::ScopeShadow::ReleaseDeviceObjects();
        AimingOverhaul::SecondView::ReleaseDeviceObjects();
        AimingOverhaul::Streak::ReleaseDeviceObjects();
        AimingOverhaul::Surroundings::ReleaseDeviceObjects();
        AimingOverhaul::WeaponDraws::ReleaseDeviceObjects();
    }

    void OnGunPass(const AimingOverhaul::Frame::Pass& pass,
                   const AimingOverhaul::WeaponDraws::Depth& depth) {
        AimingOverhaul::Blur::OnGunPass(pass, depth);
        AimingOverhaul::ScopeShadow::OnGunPass(pass);
    }

    // The eyepiece drops the scope's draws; where it drops one of the gun's depth, the surroundings
    // hide the world outside the opening.
    bool BeforeGunDraw(IDirect3DDevice9* device, const AimingOverhaul::WeaponDraws::Call& call) {
        if (AimingOverhaul::Eyepiece::BeforeGunDraw(device, call)) {
            return true;
        }
        if (call.depthPass) {
            AimingOverhaul::Surroundings::OnGunDepth(device);
        }
        return false;
    }

    // A checkbox that switches one feature, whose SetEnabled rides in `userdata`.
    using SetEnabledFn = void (*)(bool enabled);

    void __cdecl OnToggled(const FCSE_SettingValue* value, void* setEnabled) {
        reinterpret_cast<SetEnabledFn>(setEnabled)(value->asCheckbox);
    }

    void* Toggles(SetEnabledFn setEnabled) {
        return reinterpret_cast<void*>(setEnabled);
    }

    void __cdecl OnTracersChanged(const FCSE_SettingValue* value, void*) {
        AimingOverhaul::Tracers::SetEnabled(value->asCheckbox);
        AimingOverhaul::Streak::SetEnabled(value->asCheckbox);
    }

    // A scope zooms in at once only where the surroundings keep the view outside it unzoomed: both
    // on, and the seams they draw through hooked.
    bool g_eyepiece = true;
    bool g_surroundings = true;
    bool g_hooked = false;

    void FollowZoom() {
        AimingOverhaul::Aim::SetZoomAtOnce(g_hooked && g_eyepiece && g_surroundings);
    }

    void __cdecl OnEyepieceChanged(const FCSE_SettingValue* value, void*) {
        g_eyepiece = value->asCheckbox;
        AimingOverhaul::Eyepiece::SetEnabled(g_eyepiece);
        FollowZoom();
    }

    void __cdecl OnSurroundingsChanged(const FCSE_SettingValue* value, void*) {
        g_surroundings = value->asCheckbox;
        AimingOverhaul::Surroundings::SetEnabled(g_surroundings);
        FollowZoom();
    }

    // Aim's count of weapon changes as last followed.
    uint32_t g_weaponChanges = 0;

    // The weapon's data read each time it changes; the scope every frame, since it retries the mesh.
    AimingOverhaul::Aim::Followed FollowWeapon(uint8_t* weapon) {
        if (AimingOverhaul::Aim::WeaponChanges() != g_weaponChanges) {
            g_weaponChanges = AimingOverhaul::Aim::WeaponChanges();
            AimingOverhaul::Breath::FollowWeapon(weapon);
            AimingOverhaul::Weight::Follow(weapon);
            AimingOverhaul::Cartridge::Follow(weapon);
            AimingOverhaul::Tuning::Follow();
            AimingOverhaul::Recoil::FollowWeapon(weapon);
            AimingOverhaul::ShotShake::FollowWeapon(weapon);
            AimingOverhaul::Ready::Drop();
        }
        const AimingOverhaul::Scopes::Scope* scope = AimingOverhaul::Scopes::Follow(weapon);
        if (scope == nullptr) {
            return {};
        }
        return {scope->raiseReach, scope->part.whole};
    }

    // The player's pawn as the camera last saw it, and when. The camera stops seeing it out of a
    // vehicle, and a gun blocked at a wall is not refused there.
    uint8_t* g_pawn = nullptr;
    ULONGLONG g_seen = 0;
    constexpr ULONGLONG kOnFootMilliseconds = 200;

    bool OnFoot(uint8_t* pawn) {
        return pawn != nullptr && pawn == g_pawn && GetTickCount64() - g_seen < kOnFootMilliseconds;
    }

    // Whether a gun of the player's own is in the hands: not a mounted gun, the wheel, the map or the
    // monocular.
    bool GunInHands(uint8_t* pawn) {
        using namespace AimingOverhaul;
        return !std::string_view(Aim::WeaponName()).starts_with("weapons.MountedWeapons.") &&
               !Pawn::InVehicle(pawn) && !Pawn::GadgetOut(pawn);
    }

    // Fire pressed; whether the aim key is held; and whether the gun near walls or low after a sprint
    // let go of the sights it asked for.
    constexpr uint32_t kFire = FCSE::Crc32("startshooting");
    constexpr uint32_t kAim = FCSE::Crc32("startironsight");
    constexpr uint32_t kAimReleased = FCSE::Crc32("stopironsight");
    bool g_aimHeld = false;
    bool g_sightsDropped = false;

    // Whether the gun is down, swung out of a wall or held by a sprint or its end, and so neither
    // fires nor aims.
    bool GunDown() {
        return AimingOverhaul::Wall::Blocked() || AimingOverhaul::Ready::Holding();
    }

    void OnSignal(uint32_t signal) {
        AimingOverhaul::Breath::OnSignal(signal);
        AimingOverhaul::Lean::OnSignal(signal);
        if (signal == kFire || signal == kAim) {
            AimingOverhaul::Ready::Raise();
        }
        if (signal == kAim) {
            g_aimHeld = true;
        } else if (signal == kAimReleased) {
            g_aimHeld = false;
        }
    }

    // The lean, the gun near walls and after a sprint, the stance, the arms' slide behind
    // the look's turn, the recoil and the shots' shake, a hit's punch, the heart, the breath and the
    // eye's drift.
    AimingOverhaul::Aim::Adjust OnAimFrame(uint8_t* pawn, float seconds) {
        using namespace AimingOverhaul;
        // Back on foot from a load, a vehicle or a mounted gun, the player stands upright, the gun up.
        if (!OnFoot(pawn)) {
            Lean::Stop();
            Ready::Drop();
            ShotShake::Drop();
        }
        g_pawn = pawn;
        g_seen = GetTickCount64();
        const bool sprinting = Pawn::Is(pawn, Pawn::kSprint);
        const bool healing = Pawn::Healing(pawn);
        const float roll = Lean::Update(pawn, seconds, !sprinting && !healing, Body::Found());
        // Without a gun of the player's own in the hands, or in a heal, the arms are the game's.
        if (!healing && GunInHands(pawn)) {
            float forward[3];
            Aim::Forward(forward);
            Wall::Update(seconds, Aim::Eye(), forward);
            Ready::Update(seconds, sprinting, Weight::Kilograms());
            Inertia::Update(seconds, (std::max)(Aim::Settled(), Aim::Scoped()));
        } else {
            Wall::Drop();
            Ready::Drop();
            Inertia::Drop();
            ShotShake::Drop();
        }
        // Sights let go of come back once the gun is free, if the aim key is still held.
        if (GunDown()) {
            Pawn::DropSights(pawn);
            g_sightsDropped = g_aimHeld;
        } else if (g_sightsDropped) {
            if (g_aimHeld) {
                Pawn::RaiseSights(pawn);
            }
            g_sightsDropped = false;
        }
        const float stamina = Pawn::Stamina(pawn);
        const float health = Pawn::Health(pawn);
        Health::Set(health);
        Stance::Update(pawn, seconds);
        Recoil::Update(seconds);
        const ShotShake::Turn shake = ShotShake::Update(seconds);
        const Hit::Punch punch = Hit::Update(seconds);
        Body::Follow(pawn);
        Heart::Update(seconds, sprinting, stamina, health, Pawn::Shake(pawn));
        Breath::Update(seconds, Aim::Aiming(), stamina);
        return {Sway::Drift(seconds), roll + shake.roll, shake.pitch + punch.pitch,
                {0.0f, 0.0f, -punch.back}, shake.wider};
    }

    bool RefuseShot(uint8_t* pawn) {
        return GunDown() && OnFoot(pawn);
    }

    void MoveShot(uint8_t* pawn, float origin[3], float direction[3]) {
        if (OnFoot(pawn)) {
            AimingOverhaul::Body::MoveShot(pawn, origin);
            AimingOverhaul::Recoil::Bend(direction);
            AimingOverhaul::Wall::Bend(direction);
        }
    }

    // Whether the look is hooked, which the recoil that stays turns.
    bool g_lookHooked = false;

    bool TakeKick(uint8_t* pawn, const AimingOverhaul::Kick::Kick& kick) {
        if (!OnFoot(pawn)) {
            return false;
        }
        AimingOverhaul::ShotShake::Kick(kick);
        return g_lookHooked && AimingOverhaul::Recoil::Take(kick);
    }

    // A bullet landing near the player on foot throws dirt in the eye, whoever fired it.
    void OnImpact(const float point[3], uint8_t material) {
        if (OnFoot(g_pawn)) {
            AimingOverhaul::Dirt::OnImpact(point, material);
        }
    }
}

extern "C" __declspec(dllexport) bool FCSE_Load(const FCSE_PluginAPI* api) {
    if (api->apiVersion != FCSE_API_VERSION || !FCSE::Bind(api) ||
        !AimingOverhaul::Aim::Install(&OnAimFrame, &FollowWeapon)) {
        return false;
    }

    // Past the first hook a refusal would unload the plugin with that hook live, so this only logs.
    const AimingOverhaul::WeaponDraws::Listener listener = {
        &AimingOverhaul::Surroundings::BeforeColour,
        &OnGunPass,
        &BeforeGunDraw,
        &AimingOverhaul::Eyepiece::OnComposite,
    };
    g_hooked = true;
    if (!AimingOverhaul::DeviceReset::Install(&OnDeviceRelease) ||
        !AimingOverhaul::WeaponDraws::Install(listener)) {
        api->Log("nothing is drawn on the gun: the engine's renderer could not be hooked");
        g_hooked = false;
    }
    // Dirt in the eye is closest to the eye, so it goes over the eyepiece; the health's look and
    // what a hit does to the sight go over everything.
    AimingOverhaul::Frame::AddComposite(&AimingOverhaul::Dirt::OnComposite);
    AimingOverhaul::Frame::AddComposite(&AimingOverhaul::Health::OnComposite);
    AimingOverhaul::Frame::AddComposite(&AimingOverhaul::Hit::OnComposite);
    if (!AimingOverhaul::SecondView::Install(&AimingOverhaul::Surroundings::Want)) {
        api->Log("a scope's surroundings are not drawn: the second view could not be hooked");
        g_hooked = false;
    }
    FollowZoom();
    AimingOverhaul::Tracers::Install();
    AimingOverhaul::Streak::Install();
    g_lookHooked = AimingOverhaul::Look::Install(&AimingOverhaul::Sway::Wander);
    AimingOverhaul::Kick::Install(&TakeKick);
    AimingOverhaul::Ray::Install();
    AimingOverhaul::Fire::Install(&RefuseShot);
    AimingOverhaul::Manual::Install();
    AimingOverhaul::Shot::Install(&MoveShot);
    AimingOverhaul::Impact::Install(&OnImpact);
    AimingOverhaul::Damage::Install(&AimingOverhaul::Hit::OnHit, &AimingOverhaul::Health::Set);
    AimingOverhaul::Input::Install(&OnSignal);
    AimingOverhaul::Sprint::Install(&AimingOverhaul::Breath::HoldsSprint);
    AimingOverhaul::Inertia::Install();
    AimingOverhaul::Sound::Install();
    AimingOverhaul::Skeleton::Install(&AimingOverhaul::Body::OnPosed,
                                      &AimingOverhaul::Body::OnAttached);

    const FCSE_Setting settings[] = {
        {"Sway", FCSE_CHECKBOX(true), &OnToggled, Toggles(&AimingOverhaul::Sway::SetEnabled)},
        {"Hold breath", FCSE_CHECKBOX(true), &OnToggled,
         Toggles(&AimingOverhaul::Breath::SetEnabled)},
        {"Gun near walls", FCSE_CHECKBOX(true), &OnToggled,
         Toggles(&AimingOverhaul::Wall::SetEnabled)},
        {"Inertia", FCSE_CHECKBOX(true), &OnToggled,
         Toggles(&AimingOverhaul::Inertia::SetEnabled)},
        {"Gun low after sprint", FCSE_CHECKBOX(true), &OnToggled,
         Toggles(&AimingOverhaul::Ready::SetEnabled)},
        {"Recoil that stays", FCSE_CHECKBOX(true), &OnToggled,
         Toggles(&AimingOverhaul::Recoil::SetEnabled)},
        {"Shot shake", FCSE_CHECKBOX(true), &OnToggled,
         Toggles(&AimingOverhaul::ShotShake::SetEnabled)},
        {"Dirt in the eye", FCSE_CHECKBOX(true), &OnToggled,
         Toggles(&AimingOverhaul::Dirt::SetEnabled)},
        {"Being hit", FCSE_CHECKBOX(true), &OnToggled, Toggles(&AimingOverhaul::Hit::SetEnabled)},
        {"Health in the picture", FCSE_CHECKBOX(true), &OnToggled,
         Toggles(&AimingOverhaul::Health::SetEnabled)},
        {"Gun blur", FCSE_CHECKBOX(true), &OnToggled, Toggles(&AimingOverhaul::Blur::SetEnabled)},
        {"Iron sight zoom", FCSE_CHECKBOX(true), &OnToggled,
         Toggles(&AimingOverhaul::Aim::SetIronsightZoom)},
        {"Scope shadow", FCSE_CHECKBOX(true), &OnToggled,
         Toggles(&AimingOverhaul::ScopeShadow::SetEnabled)},
        {"Scope eyepiece", FCSE_CHECKBOX(true), &OnEyepieceChanged, nullptr},
        {"Scope surroundings", FCSE_CHECKBOX(true), &OnSurroundingsChanged, nullptr},
        {"Tracers", FCSE_CHECKBOX(true), &OnTracersChanged, nullptr},
    };
    api->RegisterSettings("AimingOverhaul", settings, std::size(settings));
    AimingOverhaul::Tuning::Load();
    return true;
}

// Runs after every plugin's FCSE_Load, so DevTools has loaded by now if it is installed at all.
extern "C" __declspec(dllexport) void FCSE_OnRegisterFunctions(const FCSE_PluginAPI*) {
    DevTools::Overlay::AddWindow("Aiming Overhaul", 420.0f, 500.0f,
                                 &AimingOverhaul::Tuning::DrawWindow);
}
