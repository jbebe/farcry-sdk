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
#include "engine/hires_scope.h"
#include "engine/idle_breaker.h"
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
#include "engine/world_unload.h"
#include "eyepiece.h"
#include "dunia/render.h"
#include "fcse_api.h"
#include "gun_pose.h"
#include "health.h"
#include "heart.h"
#include "hit.h"
#include "holo.h"
#include "inertia.h"
#include "inspect.h"
#include "laser.h"
#include "lean.h"
#include "manual.h"
#include "place.h"
#include "ready.h"
#include "recoil.h"
#include "scope_inertia.h"
#include "scope_shadow.h"
#include "scopes.h"
#include "shot_shake.h"
#include "sight_effects.h"
#include "sight_turn.h"
#include "stance.h"
#include "stance_dip.h"
#include "streak.h"
#include "surroundings.h"
#include "sway.h"
#include "tracers.h"
#include "tuning.h"
#include "wall.h"
#include "weight.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <iterator>
#include <optional>
#include <string_view>

namespace {
    void OnDeviceRelease() {
        AimingOverhaul::Blur::ReleaseDeviceObjects();
        AimingOverhaul::Dirt::ReleaseDeviceObjects();
        AimingOverhaul::Eyepiece::ReleaseDeviceObjects();
        AimingOverhaul::FrameCopy().Release();
        AimingOverhaul::Health::ReleaseDeviceObjects();
        AimingOverhaul::Hit::ReleaseDeviceObjects();
        AimingOverhaul::Holo::ReleaseDeviceObjects();
        AimingOverhaul::Laser::ReleaseDeviceObjects();
        AimingOverhaul::ScopeShadow::ReleaseDeviceObjects();
        AimingOverhaul::SecondView::ReleaseDeviceObjects();
        AimingOverhaul::Streak::ReleaseDeviceObjects();
        AimingOverhaul::Surroundings::ReleaseDeviceObjects();
        AimingOverhaul::WeaponDraws::ReleaseDeviceObjects();
    }

    void OnGunPass(const AimingOverhaul::Frame::Pass& pass,
                   const AimingOverhaul::WeaponDraws::Depth& depth) {
        AimingOverhaul::Blur::OnGunPass(pass, depth);
    }

    // A scope's lens, sharp, over the whole gun, its own glass and reticle included, and its shadow.
    void AfterGun(const AimingOverhaul::Frame::Pass& pass) {
        AimingOverhaul::Eyepiece::OnGunPass(pass);
        AimingOverhaul::ScopeShadow::OnGunPass(pass);
    }

    // The gun's place for the frame is worked out before its first draw.
    void BeforeGunDepth(IDirect3DDevice9*) {
        AimingOverhaul::Eyepiece::BeforeDepth();
    }

    // The zoomed world the lens shows is copied before the surroundings are laid over it.
    void BeforeGunColour(IDirect3DDevice9* device) {
        AimingOverhaul::Eyepiece::BeforeColour(device);
        AimingOverhaul::Surroundings::BeforeColour(device);
    }

    // Whether the gun as drawn is followed: a scope's lens or a holographic sight in hand.
    bool PoseWanted() {
        const AimingOverhaul::Scopes::Scope* scope = AimingOverhaul::Scopes::InHand();
        return AimingOverhaul::Eyepiece::LensCarried() ||
               (scope != nullptr && scope->holo && AimingOverhaul::Laser::Carried());
    }

    // While a lens is up the gun writes no depth before the world is drawn, so the world is shaded
    // behind it too, where the lens shows it; the world outside the lens is hidden there instead.
    bool BeforeGunDraw(IDirect3DDevice9* device, const AimingOverhaul::WeaponDraws::Call& call) {
        if (!call.depthPass || !AimingOverhaul::WeaponDraws::ZoomedFrame()) {
            return true;
        }
        AimingOverhaul::Surroundings::OnGunDepth(device);
        return false;
    }

    // The laser first: it reads the gun's matrix afresh for the others.
    void OnCameraPlaced(const float eye[3], const float forward[3]) {
        AimingOverhaul::Laser::OnCameraPlaced(eye, forward);
        AimingOverhaul::GunPose::OnCameraPlaced(eye, forward, PoseWanted());
        AimingOverhaul::Holo::OnCameraPlaced(eye, forward);
        AimingOverhaul::Eyepiece::OnCameraPlaced(eye, forward);
    }

    // A scope's reticle in its lens, and a holographic sight's reticle, over the finished frame.
    void OnComposite(IDirect3DDevice9* device, IDirect3DSurface9* frame) {
        AimingOverhaul::Eyepiece::OnComposite(device, frame);
        AimingOverhaul::Holo::OnComposite(device, frame);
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

    // A scope's view goes into its glass, zoomed at once, while switched on or where the game has no
    // sight picture for it, and only where the gun can be drawn on and its draws, the second view and
    // the engine's scope swap are all hooked.
    std::atomic<bool> g_glass{true};
    bool g_hooked = false;
    // Whether sights can be drawn, as last told to Weapon Customization; nothing before the first time.
    std::optional<bool> g_sightsTold;

    void FollowGlass(const AimingOverhaul::Scopes::Scope* scope) {
        const bool can = g_hooked && AimingOverhaul::WeaponDraws::CanDraw();
        const bool on = can && (g_glass || (scope != nullptr && scope->borrowed));
        AimingOverhaul::Eyepiece::SetEnabled(on);
        AimingOverhaul::Aim::SetZoomAtOnce(on);
        if (g_sightsTold != can) {
            g_sightsTold = can;
            const uint8_t drawn = can ? 1 : 0;
            FCSE::ApiPointer()->Send("AimingOverhaul.SightsDrawn", &drawn, sizeof(drawn));
        }
    }

    void __cdecl OnGlassChanged(const FCSE_SettingValue* value, void*) {
        g_glass = value->asCheckbox;
    }

    // Aim's count of weapon changes as last followed, and how many times the gun in hand's data has
    // been said to change, and how many of those were followed.
    uint32_t g_weaponChanges = 0;
    std::atomic<uint32_t> g_dataChanges{0};
    uint32_t g_dataFollowed = 0;

    // The gun in hand's data changed, from any thread: read it again.
    void __cdecl OnGunChanged(const char*, const void*, size_t, void*) {
        g_dataChanges++;
    }

    // The gun is raised to be looked at or lowered, from any thread: one byte, 1 raised.
    void __cdecl OnInspect(const char*, const void* data, size_t size, void*) {
        AimingOverhaul::Inspect::SetOpen(size >= 1 && *static_cast<const uint8_t*>(data) != 0);
    }

    // The weapon's data read each time it changes, or is said to.
    bool FollowWeapon(uint8_t* weapon) {
        const bool weaponChanged = AimingOverhaul::Aim::WeaponChanges() != g_weaponChanges;
        const bool dataChanged = g_dataChanges != g_dataFollowed;
        if (weaponChanged || dataChanged) {
            g_weaponChanges = AimingOverhaul::Aim::WeaponChanges();
            g_dataFollowed = g_dataChanges;
            AimingOverhaul::Breath::FollowWeapon(weapon);
            AimingOverhaul::Weight::Follow(weapon);
            AimingOverhaul::Cartridge::Follow(weapon);
            AimingOverhaul::SightTurn::Follow(weapon);
            AimingOverhaul::Tuning::Follow();
            AimingOverhaul::Laser::Follow(weapon);
            AimingOverhaul::Recoil::FollowWeapon(weapon);
            AimingOverhaul::ShotShake::FollowWeapon(weapon);
            AimingOverhaul::Eyepiece::Refollow();
        }
        if (weaponChanged) {
            AimingOverhaul::Ready::Drop();
        }
        FollowGlass(AimingOverhaul::Scopes::Follow(weapon, dataChanged));
        // A scope with its picture in its lens loses the engine's sight effects, and is up once the
        // sights are wholly raised.
        const bool lens = AimingOverhaul::Eyepiece::KeepsSwap(weapon);
        AimingOverhaul::SightEffects::Follow(weapon, lens, dataChanged);
        AimingOverhaul::WeaponDraws::SetWideGun(AimingOverhaul::Eyepiece::LensCarried());
        return lens;
    }

    // A load frees the gun in hand, and the next can come at its address.
    void OnWorldUnload() {
        AimingOverhaul::SightEffects::Forget();
        AimingOverhaul::Laser::Forget();
        AimingOverhaul::Aim::Forget();
        AimingOverhaul::Body::Forget();
        AimingOverhaul::Scopes::Forget();
        AimingOverhaul::Eyepiece::Refollow();
        AimingOverhaul::Surroundings::Rewarm();
        AimingOverhaul::Breath::Reset();
        AimingOverhaul::Look::SetMouseScale(1.0f);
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

    // Whether the gun is down, swung out of a wall, held by a sprint or its end, or raised for a
    // look, and so neither fires nor aims.
    bool GunDown() {
        return AimingOverhaul::Wall::Blocked() || AimingOverhaul::Ready::Holding() ||
               AimingOverhaul::Inspect::Blocked();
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

    // Whether the game's idle weapon inspection is held off: while the pose is up, or by the window.
    bool HoldIdle() {
        return AimingOverhaul::Inspect::Blocked() || !AimingOverhaul::Tuning::IdleInspection();
    }

    // The lean, the gun near walls and after a sprint, the stance, the arms' slide behind
    // the look's turn, the recoil and the shots' shake, a hit's punch, the heart, the breath and the
    // eye's drift.
    AimingOverhaul::Aim::Adjust OnAimFrame(uint8_t* pawn, float seconds) {
        using namespace AimingOverhaul;
        // The window's Sway checkbox goes through the setting, so the menu shows it.
        const int sway = Tuning::TakeSwayRequest();
        if (sway >= 0) {
            FCSE::ApiPointer()->SetSetting("AimingOverhaul", "Sway", sway ? "true" : "false");
        }
        // Back on foot from a load, a vehicle or a mounted gun, the player stands upright, the gun up.
        if (!OnFoot(pawn)) {
            Breath::Reset();
            Look::SetMouseScale(1.0f);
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
        const bool gunCarried = !healing && GunInHands(pawn);
        Laser::SetCarried(gunCarried);
        if (gunCarried) {
            float forward[3];
            Aim::Forward(forward);
            Wall::Update(seconds, Aim::Eye(), forward, Pawn::HandlingGun(pawn));
            Ready::Update(seconds, sprinting, Weight::Kilograms());
            Inspect::Update(seconds, true);
            Inertia::Update(seconds, (std::max)(Aim::Settled(), Aim::Scoped()));
        } else {
            Wall::Drop();
            Ready::Drop();
            Inspect::Update(seconds, false);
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
        Place::Update(seconds, gunCarried);
        StanceDip::Update(pawn, seconds, gunCarried);
        ScopeInertia::Update(seconds);
        Body::Follow(pawn);
        Heart::Update(seconds, sprinting, stamina, health, Pawn::Shake(pawn));
        // Down the irons: whatever the gun's own sight is, the one in use has no lens and no holo. A
        // scoped gun set to its irons still carries its scope's data, but its scope picture is off.
        const Scopes::Scope* sight = Scopes::InHand();
        const bool irons = gunCarried && Aim::Raised() >= 0.99f && !Eyepiece::LensCarried() &&
                           !(sight != nullptr && sight->holo) && !Aim::ScopeUp();
        Breath::SetIrons(irons);
        Look::SetMouseScale(1.0f / Breath::FocusMagnification());
        Breath::Update(seconds, Aim::Aiming(), stamina);
        return {Sway::Drift(seconds), roll + shake.roll, shake.pitch + punch.pitch,
                {0.0f, 0.0f, -punch.back}, shake.wider};
    }

    bool RefuseShot(uint8_t* pawn) {
        return GunDown() && OnFoot(pawn);
    }

    // A laser's shot, and one down a scope the gun moves freely, leaves along the barrel, which the arms'
    // recoil, the wall and the scope's own lag already turn, and down that scope the lean too; one down a
    // scope held to the eye goes the engine's way, turned by the scope's own lag. Every other shot leaves
    // from the engine's origin, the view's bone, moved to where the lean has taken it.
    void MoveShot(uint8_t* pawn, uint8_t* strategy, float origin[3], float direction[3]) {
        float look[3];
        AimingOverhaul::Aim::CameraForward(look);
        AimingOverhaul::Breath::OnShot();
        if (OnFoot(pawn)) {
            const bool barrelUp = AimingOverhaul::Eyepiece::BarrelUp();
            if (barrelUp && !AimingOverhaul::Eyepiece::FreeScope()) {
                AimingOverhaul::Body::MoveShot(pawn, origin);
                AimingOverhaul::ScopeInertia::Turn(direction);
            } else if (AimingOverhaul::Laser::MoveShot(strategy, look, origin, direction)) {
                if (barrelUp) {
                    AimingOverhaul::Body::MoveShot(pawn, origin, direction);
                }
            } else {
                AimingOverhaul::Body::MoveShot(pawn, origin);
                if (AimingOverhaul::Eyepiece::Held() < 0.5f) {
                    AimingOverhaul::Recoil::Bend(direction);
                    AimingOverhaul::Wall::Bend(direction);
                }
            }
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
        !AimingOverhaul::Aim::Install(&OnAimFrame, &FollowWeapon,
                                      &OnCameraPlaced)) {
        return false;
    }

    // Past the first hook a refusal would unload the plugin with that hook live, so this only logs.
    const AimingOverhaul::WeaponDraws::Listener listener = {
        &BeforeGunDepth,
        &BeforeGunColour,
        &OnGunPass,
        &AfterGun,
        &BeforeGunDraw,
        &OnComposite,
    };
    g_hooked = true;
    if (!AimingOverhaul::DeviceReset::Install(&OnDeviceRelease) ||
        !AimingOverhaul::WeaponDraws::Install(listener)) {
        api->Log("nothing is drawn on the gun: the engine's renderer could not be hooked");
        g_hooked = false;
    }
    if (!Dunia::RenderProfile::WidescreenTest) {
        api->Log("aim: the render profile was not found, so WidescreenFOV is taken as set");
    }
    // The laser's dot is in the world, so it goes before dirt in the eye, which is closest to the
    // eye and goes over the lens; the health's look and what a hit does to the sight go over
    // everything.
    AimingOverhaul::Frame::AddComposite(&AimingOverhaul::Eyepiece::OnLateComposite);
    AimingOverhaul::Frame::AddComposite(&AimingOverhaul::Laser::OnComposite);
    AimingOverhaul::Frame::AddComposite(&AimingOverhaul::Dirt::OnComposite);
    AimingOverhaul::Frame::AddComposite(&AimingOverhaul::Health::OnComposite);
    AimingOverhaul::Frame::AddComposite(&AimingOverhaul::Hit::OnComposite);
    if (!AimingOverhaul::SecondView::Install(&AimingOverhaul::Surroundings::Want)) {
        api->Log("a scope's surroundings are not drawn: the second view could not be hooked");
        g_hooked = false;
    }
    if (!AimingOverhaul::HiResScope::Install(&AimingOverhaul::Eyepiece::KeepsSwap)) {
        g_hooked = false;
    }
    api->Listen("AimingOverhaul.GunChanged", &OnGunChanged, nullptr);
    api->Listen("AimingOverhaul.Inspect", &OnInspect, nullptr);
    AimingOverhaul::SightEffects::Install();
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
    AimingOverhaul::IdleBreaker::Install(&HoldIdle);
    AimingOverhaul::WorldUnload::Install(&OnWorldUnload);
    AimingOverhaul::Laser::Install();
    AimingOverhaul::Inertia::Install();
    AimingOverhaul::Sound::Install();
    AimingOverhaul::Skeleton::Install(&AimingOverhaul::Body::OnPosed,
                                      &AimingOverhaul::Body::OnAttached, &AimingOverhaul::GunPose::OnPlaced);

    const FCSE_Setting settings[] = {
        {"Sway", FCSE_CHECKBOX(true), &OnToggled, Toggles(&AimingOverhaul::Sway::SetEnabled)},
        {"Hold breath", FCSE_CHECKBOX(true), &OnToggled,
         Toggles(&AimingOverhaul::Breath::SetEnabled)},
        {"Focus", FCSE_CHECKBOX(true), &OnToggled, Toggles(&AimingOverhaul::Breath::SetFocusEnabled)},
        {"Gun near walls", FCSE_CHECKBOX(true), &OnToggled,
         Toggles(&AimingOverhaul::Wall::SetEnabled)},
        {"Inertia", FCSE_CHECKBOX(true), &OnToggled,
         Toggles(&AimingOverhaul::Inertia::SetEnabled)},
        {"Guns held alike", FCSE_CHECKBOX(true), &OnToggled, Toggles(&AimingOverhaul::Place::SetEnabled)},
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
        {"Scope in the glass", FCSE_CHECKBOX(true), &OnGlassChanged, nullptr},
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
