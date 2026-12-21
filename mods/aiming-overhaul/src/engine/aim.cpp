// The player's aim, as the first-person camera sees it once a frame, and the eye's place off the gun.
//
// See docs/docs/engine-internals/first-person-aiming.md.
#include "engine/aim.h"

#include "dunia/inventory.h"
#include "dunia/player.h"
#include "dunia/render.h"
#include "ease.h"
#include "engine/entity_name.h"
#include "engine/frame.h"
#include "engine/memory.h"
#include "engine/pawn.h"
#include "breath.h"
#include "tuning.h"
#include "fcse_api.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>

namespace {
    using AimingOverhaul::Field;
    using AimingOverhaul::Aim::HasScope;

    // All __thiscall, which a free function spells __fastcall with an unused EDX.
    using UpdateFn = void(__fastcall*)(uint8_t* camera, void* unused, float seconds, uint32_t flags);
    using UpdateCameraOffsetFn = void(__fastcall*)(uint8_t* camera, void* unused, float seconds,
                                                   uint8_t* pawn);
    using UpdateFovFn = void(__fastcall*)(uint8_t* camera, void* unused, uint8_t* pawn,
                                          float seconds);
    using EquippedWeaponFn = uint8_t*(__fastcall*)(uint8_t* inventory);
    using PlayerCameraFn = uint8_t*(__cdecl*)();
    using SceneCameraFn = uint8_t*(__fastcall*)(uint8_t* camera);

    FCSE::Relocation<UpdateFn> g_update{FCSE::Uplay(0x00693C00)};
    FCSE::Relocation<SceneCameraFn> g_sceneCamera{FCSE::Uplay(0x00504CE0)};
    FCSE::Relocation<UpdateCameraOffsetFn> g_updateCameraOffset{FCSE::Uplay(0x00693490)};
    FCSE::Relocation<UpdateFovFn> g_updateFov{FCSE::Uplay(0x00692E30)};
    FCSE::Relocation<EquippedWeaponFn> g_equippedWeapon{FCSE::Uplay(0x00127DA0)};
    FCSE::Relocation<PlayerCameraFn> g_playerCamera{FCSE::Uplay(0x0070C210)};

    UpdateFn g_originalUpdate = nullptr;
    UpdateCameraOffsetFn g_originalUpdateCameraOffset = nullptr;
    UpdateFovFn g_originalUpdateFov = nullptr;

    // CCameraPawnComponent: the view's pitch up and roll right over the body's, in radians, which
    // also turn the eye's offset; the eye's offset in the view's axes, x right, y ahead, z up; and
    // the field of view in radians, unaimed, as this frame's, and the noise added to it. Update's
    // `this` is the component's second base.
    constexpr ptrdiff_t kViewPitch = 0xD0;
    constexpr ptrdiff_t kViewRoll = 0xD4;
    constexpr ptrdiff_t kEyeRight = 0xE8;
    constexpr ptrdiff_t kEyeAhead = 0xEC;
    constexpr ptrdiff_t kEyeUp = 0xF0;
    constexpr ptrdiff_t kBaseFov = 0x70;
    constexpr ptrdiff_t kFov = 0x108;
    constexpr ptrdiff_t kFovNoise = 0x11C;
    constexpr ptrdiff_t kSecondBase = 4;
    // The scene camera's position in the world.
    constexpr ptrdiff_t kScenePosition = 0x08;
    // And its pitch up and yaw left, in radians.
    constexpr ptrdiff_t kScenePitch = 0x6C;
    constexpr ptrdiff_t kSceneYaw = 0x74;
    // An entity's binding to what it hangs from.
    constexpr ptrdiff_t kEntityBinding = 0x78;

    // In CPawn's data, the effective look and the inventory.
    using AimingOverhaul::Pawn::kEffectivePitch;
    using AimingOverhaul::Pawn::kEffectiveYaw;
    using AimingOverhaul::Pawn::kInventory;
    // Also in it, two eased fields of view, each with how far the view has gone to it: another's,
    // and the iron sights', which the weapon's transition curve takes from nought to one.
    constexpr ptrdiff_t kIronsightWeight = 0xF0;
    constexpr ptrdiff_t kOtherWeight = 0x10C;
    constexpr ptrdiff_t kOtherFov = 0x110;

    // CFCXWeapon: the scope picture as last asked for, and whether the weapon has one.
    constexpr ptrdiff_t kScopeShown = 0x84;

    // Seconds to settle into the sights, and to let go of them.
    constexpr float kSettle = 0.4f;
    // The fastest turn, in radians a second; faster in a frame is a cut, not a turn.
    constexpr float kFastestTurn = 10.0f;

    AimingOverhaul::Aim::FrameFn g_frame = nullptr;
    AimingOverhaul::Aim::FollowWeaponFn g_followWeapon = nullptr;
    AimingOverhaul::Aim::PlacedFn g_placed = nullptr;
    // The aimed vertical scale until the screen's constant is read: 74 degrees across a 16:9 screen.
    constexpr float kFallbackScaleY = 2.3592f;
    // The share of the raise by which the view is at the aim's field of view: the engine's weight
    // jumps to one from about 0.85 as a scope's sight picture comes up.
    constexpr float kAimedAt = 0.85f;
    std::atomic<bool> g_zoomAtOnce{true};
    // AimScaleY for the camera's unaimed angle, worked out once a frame; nought until there is one.
    std::atomic<float> g_scaleY{0.0f};

    std::atomic<float> g_raised{0.0f};
    std::atomic<bool> g_ironsightZoom{true};
    // Whether the gun's iron-sight flag started the iron-sight field of view under way.
    bool g_gunSights = false;
    float g_sights = 0.0f;
    float g_scope = 0.0f;
    std::atomic<float> g_settled{0.0f};
    std::atomic<float> g_scoped{0.0f};
    std::atomic<bool> g_scopeUp{false};
    std::atomic<bool> g_aiming{false};

    std::atomic<float> g_magnification{1.0f};
    std::atomic<float> g_fov{1.0f};
    std::atomic<uint8_t*> g_playerPawn{nullptr};
    // The unit direction the camera was last placed looking, in the world.
    float g_cameraForward[3] = {0.0f, 1.0f, 0.0f};

    // The equipped weapon as last seen, its name, how many times it has changed, and whether the
    // engine never shows its scope's sight picture.
    uint8_t* g_weapon = nullptr;
    char g_weaponName[64] = {};
    std::atomic<uint32_t> g_weaponChanges{0};
    bool g_sightsScope = false;

    // What was added to the eye and the view during the camera update under way, and to which
    // camera.
    uint8_t* g_addedTo = nullptr;
    AimingOverhaul::Aim::Offset g_added = {};
    float g_addedAhead = 0.0f;
    float g_addedPitch = 0.0f;
    float g_addedRoll = 0.0f;
    // How much wider the field of view is to be, as a share.
    float g_widened = 0.0f;

    // Adds what is added to the camera, or with a `sign` of -1 takes it off again.
    void Shift(uint8_t* camera, float sign) {
        Field<float>(camera, kEyeRight) += sign * g_added.right;
        Field<float>(camera, kEyeUp) += sign * g_added.up;
        Field<float>(camera, kEyeAhead) += sign * g_addedAhead;
        Field<float>(camera, kViewPitch) += sign * g_addedPitch;
        Field<float>(camera, kViewRoll) += sign * g_addedRoll;
    }

    // The eye as last placed.
    float g_eye[3] = {};
    bool g_eyePlaced = false;

    // The look as last followed, radians, pitch up and yaw left, for which pawn, and how fast it has
    // been turning, in radians a second.
    uint8_t* g_lookPawn = nullptr;
    float g_lastPitch = 0.0f;
    float g_lastYaw = 0.0f;
    AimingOverhaul::Aim::Turning g_turning = {};

    // Notes the equipped weapon's name each time it changes.
    void FollowWeapon(uint8_t* weapon) {
        if (weapon != g_weapon) {
            g_weapon = weapon;
            AimingOverhaul::EntityName::Read(weapon, g_weaponName);
            g_weaponChanges++;
        }
        g_sightsScope = g_followWeapon(weapon);
    }

    // Whether that sight picture is up: the engine's as it shows it, or for a scope the engine
    // never shows, once the sights are wholly raised.
    bool SightPictureUp(uint8_t* weapon, uint8_t* data) {
        if (!HasScope(weapon)) {
            return false;
        }
        return g_sightsScope ? Field<float>(data, kIronsightWeight) >= 1.0f
                             : Field<uint8_t>(weapon, kScopeShown) != 0;
    }

    // How fast the look turns.
    void FollowLook(uint8_t* pawn, uint8_t* data, float seconds) {
        const float pitch = Field<float>(data, kEffectivePitch);
        const float yaw = Field<float>(data, kEffectiveYaw);
        if (pawn != g_lookPawn || seconds <= 0.0f) {
            g_lookPawn = pawn;
            g_lastPitch = pitch;
            g_lastYaw = yaw;
            g_turning = {};
            return;
        }
        // Yaw is left; it wraps at a turn.
        const float yawStep = std::remainder(yaw - g_lastYaw, 2.0f * std::numbers::pi_v<float>);
        const float right = std::clamp(-yawStep / seconds, -kFastestTurn, kFastestTurn);
        const float up = std::clamp((pitch - g_lastPitch) / seconds, -kFastestTurn, kFastestTurn);
        g_lastPitch = pitch;
        g_lastYaw = yaw;
        g_turning = {right, up};
    }

    void __fastcall UpdateCameraOffsetDetour(uint8_t* camera, void* unused, float seconds,
                                             uint8_t* pawn) {
        g_originalUpdateCameraOffset(camera, unused, seconds, pawn);
        if (camera != g_playerCamera()) {
            return;
        }

        g_playerPawn = pawn;
        uint8_t* data = AimingOverhaul::Pawn::Data(pawn);
        const bool sights = AimingOverhaul::Pawn::Is(pawn, AimingOverhaul::Pawn::kIronsight);
        uint8_t* weapon = g_equippedWeapon(data + kInventory);
        FollowWeapon(weapon);
        // The scope's sight picture outlasts the iron sights by a few frames as the scope goes.
        const bool scope = SightPictureUp(weapon, data);
        const float step = seconds / kSettle;
        // The iron sights let go at once when a scope's own sight picture comes up, and the scope
        // when it goes.
        g_sights = scope ? 0.0f : AimingOverhaul::Approach(g_sights, sights ? 1.0f : 0.0f, step);
        g_scope = scope ? AimingOverhaul::Approach(g_scope, 1.0f, step) : 0.0f;
        const float settled = AimingOverhaul::Ease(g_sights);
        const float scoped = AimingOverhaul::Ease(g_scope);
        g_settled = settled;
        g_scoped = scoped;
        g_scopeUp = scope;
        g_aiming = settled > 0.0f || scope;
        FollowLook(pawn, data, seconds);

        // Down the iron sights the eye drifts off the gun.
        const AimingOverhaul::Aim::Adjust adjust = g_frame(pawn, seconds);
        g_added = {adjust.drift.right * settled + adjust.eye.right,
                   adjust.drift.up * settled + adjust.eye.up};
        g_addedAhead = adjust.eye.ahead;
        g_addedPitch = adjust.pitch;
        g_addedRoll = adjust.roll;
        g_widened = adjust.wider;
        Shift(camera, 1.0f);
        g_addedTo = camera;
    }

    // The field of view worked out again: every gun's sights ease the view to the unaimed view narrowed
    // by one factor, or keep it unaimed where the iron-sight zoom is switched off, and a scope's
    // magnification is wholly in while its sight picture is up and wholly out while it is not.
    void Rezoom(uint8_t* camera, uint8_t* pawn) {
        uint8_t* data = AimingOverhaul::Pawn::Data(pawn);
        uint8_t* weapon = g_equippedWeapon(data + kInventory);
        const float raised = (std::min)(1.0f, Field<float>(data, kIronsightWeight) / kAimedAt);
        g_raised = (std::max)(raised, 0.0f);
        if (raised <= 0.0f) {
            g_gunSights = false;
            return;
        }
        g_gunSights |= AimingOverhaul::Pawn::Is(pawn, AimingOverhaul::Pawn::kIronsight);
        const bool scope = HasScope(weapon);
        if (!scope && !g_gunSights) {
            return;
        }
        const float base = Field<float>(camera, kBaseFov);
        const float scoped = Field<float>(data, Dunia::CPawn::kIronsightFieldOfView);
        if (scope) {
            g_magnification = std::tan(0.5f * base) / std::tan(0.5f * scoped);
            if (!g_zoomAtOnce) {
                return;
            }
        }
        float fov = base;
        fov += (Field<float>(data, kOtherFov) - fov) * Field<float>(data, kOtherWeight);
        // Focusing down the iron sights narrows the view further.
        const float focus = scope ? 1.0f : AimingOverhaul::Breath::FocusMagnification();
        if (scope || g_ironsightZoom) {
            // The scale on screen goes as one over the tangent of half the angle, whichever way the
            // engine fits the angle to a wide screen.
            const float view = 2.0f * std::atan(std::tan(0.5f * fov) / (AimingOverhaul::Tuning::Sights().zoom * focus));
            fov += (view - fov) * raised;
        }
        if (scope && SightPictureUp(weapon, data)) {
            fov = scoped;
        }
        Field<float>(camera, kFov) = fov + Field<float>(camera, kFovNoise);
    }

    // The aim's vertical projection scale for the base field of view `base`: the screen's constant,
    // the projection's vertical scale times the tangent of half the angle, over that tangent, times the
    // aim's zoom. The constant is the engine's stretch with WidescreenFOV set, the aspect without it.
    float ScaleYFor(float base) {
        const float aspect = static_cast<float>(AimingOverhaul::Frame::Width()) /
                             static_cast<float>(AimingOverhaul::Frame::Height());
        const float constant = Dunia::RenderProfile::Stretched() || !(aspect > 0.0f)
                                   ? 1.0f / Dunia::RenderProfile::kWidescreenStretch
                                   : aspect;
        return constant / std::tan(0.5f * base) * AimingOverhaul::Tuning::Sights().zoom;
    }

    // The engine works the field of view out afresh each frame, so it is widened afresh too.
    void __fastcall UpdateFovDetour(uint8_t* camera, void* unused, uint8_t* pawn, float seconds) {
        g_originalUpdateFov(camera, unused, pawn, seconds);
        if (camera != g_playerCamera()) {
            return;
        }
        const float base = Field<float>(camera, kBaseFov);
        g_scaleY = base > 0.0f ? ScaleYFor(base) : 0.0f;
        Rezoom(camera, pawn);
        Field<float>(camera, kFov) *= 1.0f + g_widened;
        g_fov = Field<float>(camera, kFov);
    }

    void __fastcall UpdateDetour(uint8_t* camera, void* unused, float seconds, uint32_t flags) {
        g_originalUpdate(camera, unused, seconds, flags);
        if (g_addedTo != nullptr) {
            Shift(g_addedTo, -1.0f);
            g_addedTo = nullptr;
        }
        uint8_t* component = camera - kSecondBase;
        if (component == g_playerCamera()) {
            uint8_t* scene = g_sceneCamera(component);
            const float* eye = &Field<float>(scene, kScenePosition);
            std::copy(eye, eye + 3, g_eye);
            g_eyePlaced = true;
            const float pitch = Field<float>(scene, kScenePitch);
            const float yaw = Field<float>(scene, kSceneYaw);
            const float level = std::cos(pitch);
            const float forward[3] = {-std::sin(yaw) * level, std::cos(yaw) * level, std::sin(pitch)};
            std::copy(forward, forward + 3, g_cameraForward);
            g_placed(g_eye, forward);
        }
    }
}

bool AimingOverhaul::Aim::Install(FrameFn frame, FollowWeaponFn followWeapon, PlacedFn placed) {
    const FCSE_PluginAPI* api = FCSE::ApiPointer();
    if (!g_update || !g_updateCameraOffset || !g_equippedWeapon || !g_playerCamera ||
        !g_sceneCamera) {
        api->Log("aim: the camera functions were not found in this build");
        return false;
    }

    g_frame = frame;
    g_followWeapon = followWeapon;
    g_placed = placed;
    if (!Hook(g_update.address(), &UpdateDetour, &g_originalUpdate)) {
        return false;
    }
    // A plugin refused past its first hook is unloaded with that hook live, so this only logs.
    if (!Hook(g_updateCameraOffset.address(), &UpdateCameraOffsetDetour,
              &g_originalUpdateCameraOffset)) {
        api->Log("aim: the camera offset cannot be hooked, so nothing follows the sights");
    }
    if (!Hook(g_updateFov.address(), &UpdateFovDetour, &g_originalUpdateFov)) {
        api->Log("aim: the field of view cannot be hooked, so a scope zooms in as it comes up");
    }
    return true;
}

void AimingOverhaul::Aim::SetZoomAtOnce(bool atOnce) {
    g_zoomAtOnce = atOnce;
}

float AimingOverhaul::Aim::AimScaleY() {
    return g_scaleY > 0.0f ? g_scaleY.load() : kFallbackScaleY;
}

float AimingOverhaul::Aim::Raised() {
    return g_raised;
}

void AimingOverhaul::Aim::SetIronsightZoom(bool enabled) {
    g_ironsightZoom = enabled;
}

const char* AimingOverhaul::Aim::WeaponName() {
    return g_weaponName;
}

uint32_t AimingOverhaul::Aim::WeaponChanges() {
    return g_weaponChanges;
}

bool AimingOverhaul::Aim::HasScope(uint8_t* weapon) {
    return weapon != nullptr && Field<uint8_t>(weapon, Dunia::CFCXWeapon::kUseHiResScope) != 0;
}

uint8_t* AimingOverhaul::Aim::PlayerPawn() {
    return g_playerPawn;
}

float AimingOverhaul::Aim::Fov() {
    return g_fov;
}

float AimingOverhaul::Aim::Settled() {
    return g_settled;
}

float AimingOverhaul::Aim::Scoped() {
    return g_scoped;
}

bool AimingOverhaul::Aim::ScopeUp() {
    return g_scopeUp;
}

bool AimingOverhaul::Aim::Aiming() {
    return g_aiming;
}

void AimingOverhaul::Aim::Forget() {
    g_weapon = nullptr;
    g_lookPawn = nullptr;
}

AimingOverhaul::Aim::Turning AimingOverhaul::Aim::Turned() {
    return g_turning;
}

float AimingOverhaul::Aim::Magnification() {
    return g_magnification;
}

const float* AimingOverhaul::Aim::Eye() {
    return g_eyePlaced ? g_eye : nullptr;
}

uint8_t* AimingOverhaul::Aim::CameraBinding() {
    uint8_t* camera = g_playerCamera ? g_playerCamera() : nullptr;
    auto* entity = camera != nullptr ? static_cast<uint8_t*>(
                                           FCSE::ApiPointer()->EntityData->EntityOf(camera))
                                     : nullptr;
    return entity != nullptr ? Field<uint8_t*>(entity, kEntityBinding) : nullptr;
}

uint8_t* AimingOverhaul::Aim::WeaponBinding(uint8_t* weapon) {
    auto* entity = static_cast<uint8_t*>(AimingOverhaul::EntityOf(weapon));
    return entity != nullptr ? Field<uint8_t*>(entity, kEntityBinding) : nullptr;
}

void AimingOverhaul::Aim::CameraForward(float out[3]) {
    std::copy(g_cameraForward, g_cameraForward + 3, out);
}

void AimingOverhaul::Aim::Forward(float out[3]) {
    const float level = std::cos(g_lastPitch);
    out[0] = -std::sin(g_lastYaw) * level;
    out[1] = std::cos(g_lastYaw) * level;
    out[2] = std::sin(g_lastPitch);
}
