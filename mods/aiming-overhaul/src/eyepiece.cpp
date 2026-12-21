// The lens is the scope's ocular placed off the camera from the gun as the engine placed it, at the
// aim's field of view; the picture in it is the zoomed world copied before the gun's colour pass lays
// anything over it, at its middle, where a shot goes, or where a free scope points.
#include "eyepiece.h"

#include "dunia/inventory.h"
#include "ease.h"
#include "engine/aim.h"
#include "engine/camera_ring.h"
#include "engine/com.h"
#include "engine/frame.h"
#include "engine/image_file.h"
#include "engine/memory.h"
#include "engine/plain_copy.h"
#include "engine/screen_draw.h"
#include "engine/shader.h"
#include "engine/weapon_draws.h"
#include "fcse_api.h"
#include "gun_pose.h"
#include "laser.h"
#include "math3.h"
#include "scope_inertia.h"
#include "stance_dip.h"
#include "tuning.h"

#include "eyepiece_reticle_ps.h"
#include "glass_ps.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstring>
#include <limits>
#include <map>
#include <string>

namespace {
    using AimingOverhaul::Field;
    using AimingOverhaul::Scopes::Scope;

    // The glass, at the lens's rim: how far the view is pulled in, how far red and blue part from
    // green for each time the scope magnifies, and how much the view darkens.
    constexpr float kPincushion = 0.12f;
    constexpr float kFringePerMagnification = 0.004f;
    constexpr float kRimDarkening = 0.5f;

    // The share of the screen's height every scope's lens fills at the aim's field of view, and so the
    // angle it fills for the eye behind it, about 17 degrees.
    constexpr float kLensShare = 0.35f;

    // The eye settling behind the lens: across the view, the share of what is left that it moves
    // each frame until it first sits within kSettled metres of its place, and after that, so that
    // quick turns, a kick and sway still take the lens off the eye while it finds its place again over
    // a second or two. Along the view it keeps its distance from the lens at once, as the head rides
    // back with the gun on a shot.
    constexpr float kFirstSettling = 0.3f;
    constexpr float kSettling = 0.03f;

    constexpr float kSettled = 0.002f;
    // How far the reticle moves against the picture for each metre the eye is off the axis, in lens
    // radii: a second focal plane scope set for a hundred metres.
    constexpr float kParallax = 10.0f;

    using AimingOverhaul::Eyepiece::kHalo;
    using AimingOverhaul::Eyepiece::kHeat;

    AimingOverhaul::PixelShader g_reticleShader{"eyepiece reticle", g_eyepieceReticlePixelShader};
    AimingOverhaul::PixelShader g_glassShader{"eyepiece glass", g_glassPixelShader};
    AimingOverhaul::PlainCopy g_copy{"lens"};

    std::atomic<bool> g_enabled{true};

    // The lens as the game thread found it: the camera it was found with, the ocular's centre and the
    // scope's axis in the world, and how far the eye is off its place behind it, right and up, in
    // metres.
    struct Placement {
        float eye[3];
        float forward[3];
        float ocular[3];
        float axis[3];
        float eyeOff[2];
    };
    AimingOverhaul::CameraRing<Placement> g_placements;

    // How far the gun drawn this frame is moved along the view, in the world's axes, on the render
    // thread.
    float g_shift[3] = {};
    // How far the gun's axis points above and to the left of the view, in radians, as last placed.
    float g_axisPitch = 0.0f;
    float g_axisYaw = 0.0f;
    // The frame that shift was worked out for.
    uint32_t g_shiftFrame = AimingOverhaul::Frame::kNever;

    // The ocular this frame and the frame it was measured in; the frame the lens's picture was copied
    // in, and the frame the reticle was drawn in.
    AimingOverhaul::Eyepiece::Opening g_ocular = {};
    uint32_t g_ocularFrame = AimingOverhaul::Frame::kNever;
    uint32_t g_openFrame = AimingOverhaul::Frame::kNever;
    uint32_t g_composedFrame = AimingOverhaul::Frame::kNever;

    // The eye's offset learned for each scoped archetype; the weapon it was last settled for, its
    // archetype and that one's learned offset, null before there is one.
    std::map<std::string, std::array<float, 3>> g_learned;
    const uint8_t* g_settledFor = nullptr;
    std::string g_settledArchetype;
    std::array<float, 3>* g_settled = nullptr;
    bool g_firstSettled = false;
    double g_settledAt = 0.0;

    // The texture made from this reticle's image, on the device that owns it.
    IDirect3DDevice9* g_reticleOwner = nullptr;
    char g_reticleOf[sizeof(Scope::reticle)] = {};
    IDirect3DTexture9* g_reticle = nullptr;

    // The weapon in hand's lens, while its scope is the sight in use: Weapon Customization takes the
    // scope picture's flag off a scoped gun set to its irons.
    const Scope* LensInHand() {
        const Scope* scope = AimingOverhaul::Scopes::InHand();
        return g_enabled && scope != nullptr && scope->Lens() &&
                       AimingOverhaul::Aim::HasScope(AimingOverhaul::Scopes::Weapon())
                   ? scope
                   : nullptr;
    }

    // Whether the lens in hand is a scope the arms hold to the eye, rather than one the gun moves freely.
    bool HeldInHand() {
        const Scope* scope = LensInHand();
        return scope != nullptr && !scope->free && AimingOverhaul::Laser::Carried();
    }

    // How far behind the lens the eye sees it fill kLensShare of the screen's height, in metres.
    float EyeRelief(const Scope& scope) {
        return scope.ocularRadius * AimingOverhaul::Aim::AimScaleY() / kLensShare;
    }

    // How far behind the lens the eye settles to, in metres: its relief, less the gun's own value.
    float EyePlace(const Scope& scope) {
        return EyeRelief(scope) - AimingOverhaul::Tuning::InHand().scopeCloser;
    }

    // A point on screen, off the screen's centre in screen heights, y down, and its depth; false
    // nearer than the camera's plane allows.
    bool OnScreen(const AimingOverhaul::Frame::Camera& camera, const float point[3], float at[2],
                  float& depth) {
        float pixel[2];
        if (!AimingOverhaul::Frame::Project(camera, point, pixel, depth, 0.01f)) {
            return false;
        }
        const float height = static_cast<float>(AimingOverhaul::Frame::Height());
        at[0] = (pixel[0] - 0.5f * static_cast<float>(AimingOverhaul::Frame::Width())) / height;
        at[1] = (pixel[1] - 0.5f * height) / height;
        return true;
    }

    // The gun's iron-sight camera offset, which places the eye down its sights, right, ahead and up.
    float* EyeOffset(uint8_t* weapon) {
        uint8_t* impl = weapon != nullptr ? Field<uint8_t*>(weapon, Dunia::CWeapon::kImplementation) : nullptr;
        return impl != nullptr ? &Field<float>(impl, Dunia::SWeaponImpl::kCameraOffsetIronsight) : nullptr;
    }

    // Moves the eye toward its place behind the lens, `m` the gun's root matrix, and gives how far it
    // is off that place across the view, right and up, before it moves.
    void Settle(const Scope& scope, const float m[16], const float eye[3], const float forward[3],
                float eyeOff[2]) {
        eyeOff[0] = eyeOff[1] = 0.0f;
        uint8_t* weapon = AimingOverhaul::Scopes::Weapon();
        float* offset = EyeOffset(weapon);
        if (offset == nullptr) {
            return;
        }
        if (weapon != g_settledFor) {
            g_settledFor = weapon;
            g_settledArchetype = AimingOverhaul::Aim::WeaponName();
            const auto learned = g_learned.find(g_settledArchetype);
            g_settled = learned != g_learned.end() ? &learned->second : nullptr;
            g_firstSettled = g_settled != nullptr;
            if (g_firstSettled) {
                std::copy(g_settled->begin(), g_settled->end(), offset);
            }
        }
        const double now = AimingOverhaul::Now();
        const double seconds = std::clamp(now - g_settledAt, 0.0, 0.1);
        g_settledAt = now;
        if (!AimingOverhaul::Aim::ScopeUp()) {
            return;
        }
        // On the scope's axis, as far behind the lens as fills the eye's view with its apparent field,
        // nearer the lens by the gun's own value.
        const float place[3] = {scope.ocular[0], scope.ocular[1] - EyePlace(scope), scope.ocular[2]};
        float target[3];
        AimingOverhaul::Transform(m, place, target);
        const float miss[3] = {target[0] - eye[0], target[1] - eye[1], target[2] - eye[2]};
        float right[3];
        float up[3];
        if (!AimingOverhaul::ViewBasis(forward, right, up)) {
            return;
        }
        // The eye is off the lens by the whole miss, but settles only to where the gun rests: the
        // place with the gun's own dynamic offset taken out.
        float rest[3] = {target[0], target[1], target[2]};
        AimingOverhaul::Body::Displaced(AimingOverhaul::ScopeInertia::Posed() + AimingOverhaul::StanceDip::Posed(), eye, right, forward, up,
                                        rest);
        const float restMiss[3] = {miss[0] - (rest[0] - target[0]), miss[1] - (rest[1] - target[1]),
                                   miss[2] - (rest[2] - target[2])};
        eyeOff[0] = -AimingOverhaul::Dot(miss, right);
        eyeOff[1] = -AimingOverhaul::Dot(miss, up);
        const float along[3] = {AimingOverhaul::Dot(restMiss, right),
                                AimingOverhaul::Dot(restMiss, forward),
                                AimingOverhaul::Dot(restMiss, up)};
        const float distance = std::sqrt(AimingOverhaul::Dot(along, along));
        if (!g_firstSettled && distance < kSettled) {
            g_firstSettled = true;
        }
        const float perFrame = g_firstSettled ? kSettling : kFirstSettling;
        const float share = AimingOverhaul::PerFrameShare(perFrame, seconds);
        for (int i = 0; i < 3; i++) {
            offset[i] += share * along[i];
        }
        if (g_settled == nullptr) {
            g_settled = &g_learned[g_settledArchetype];
        }
        std::copy(offset, offset + 3, g_settled->begin());
    }

    // The camera the gun, and so its lens, is drawn with: the frame's, at the aim's field of view.
    AimingOverhaul::Frame::Camera Wide(const AimingOverhaul::Frame::Camera& camera) {
        AimingOverhaul::Frame::Camera wide = camera;
        const float widen = AimingOverhaul::Aim::AimScaleY() / camera.scaleY;
        wide.scaleX *= widen;
        wide.scaleY *= widen;
        return wide;
    }

    // Moves the placement's ocular along the view to where the eye is its place behind it, whatever
    // the gun's own animation does: a shot's throws it back at the eye faster than the eye can
    // settle. Pulled toward the eye by `share` of the way, never nearer the eye than its place, so
    // the scope comes to its final distance and stays. `shift` is how far it moved, along the view,
    // which is the result: positive away from the eye.
    float KeepRelief(const Scope& scope, Placement& placement, float share, float shift[3]) {
        const float back = EyePlace(scope);
        float along = 0.0f;
        for (int i = 0; i < 3; i++) {
            along += (placement.eye[i] - placement.ocular[i] + placement.axis[i] * back) *
                     placement.forward[i];
        }
        if (along < 0.0f) {
            along *= share;
        }
        for (int i = 0; i < 3; i++) {
            shift[i] = placement.forward[i] * along;
            placement.ocular[i] += shift[i];
        }
        return along;
    }

    // Where the lens's picture is, off the screen's centre in screen heights, for a scope pointing
    // along `axis`, seen from `camera`.
    void PointAt(const AimingOverhaul::Frame::Camera& camera, const float axis[3],
                 AimingOverhaul::Eyepiece::Opening& opening) {
        const float ahead = AimingOverhaul::Dot(axis, camera.direction);
        if (ahead > 0.0f) {
            opening.pictureX = 0.5f * camera.scaleX * AimingOverhaul::Dot(axis, camera.right) / ahead *
                               static_cast<float>(AimingOverhaul::Frame::Width()) /
                               static_cast<float>(AimingOverhaul::Frame::Height());
            opening.pictureY = -0.5f * camera.scaleY * AimingOverhaul::Dot(axis, camera.up) / ahead;
        }
    }

    // The direction the scope in `scope` points, seen from `camera`: along the gun's `axis` where the gun
    // moves it freely, else along the view turned by the scope's own lag, which is nothing at rest.
    void SightAxis(const Scope& scope, const AimingOverhaul::Frame::Camera& camera, const float axis[3],
                   float out[3]) {
        if (scope.free) {
            std::copy(axis, axis + 3, out);
        } else {
            std::copy(camera.direction, camera.direction + 3, out);
            AimingOverhaul::ScopeInertia::Turn(out);
        }
    }

    // How far the eye, `place` from the lens's place behind the ocular, is off the scope's axis and
    // behind that place, `axis` the axis and `right` and `up` the camera's.
    void EyeAt(const float place[3], const float axis[3], const float right[3], const float up[3],
               AimingOverhaul::Eyepiece::Opening& opening) {
        const float along = AimingOverhaul::Dot(place, axis);
        const float across[3] = {place[0] - axis[0] * along, place[1] - axis[1] * along,
                                 place[2] - axis[2] * along};
        opening.eyeRight = -AimingOverhaul::Dot(across, right);
        opening.eyeUp = -AimingOverhaul::Dot(across, up);
        opening.eyeBehind = (std::max)(along, 0.0f);
    }

    // The lens on screen for this frame's camera, from the game thread's placement.
    bool Measure(const Placement& placement, const Scope& scope,
                 const AimingOverhaul::Frame::Camera& camera,
                 AimingOverhaul::Eyepiece::Opening& opening) {
        const AimingOverhaul::Frame::Camera wide = Wide(camera);
        float centre[2];
        float depth;
        if (!OnScreen(wide, placement.ocular, centre, depth)) {
            return false;
        }
        const float radius = 0.5f * wide.scaleY * scope.ocularRadius / depth;
        opening = {.x = centre[0],
                   .y = centre[1],
                   .radius = radius,
                   .eyeRight = placement.eyeOff[0],
                   .eyeUp = placement.eyeOff[1],
                   .exitPupil = scope.ExitPupilRadius(),
                   .tanPerRadius = scope.ocularRadius / depth,
                   .widen = wide.scaleY / camera.scaleY,
                   .free = scope.free};
        float pointing[3];
        SightAxis(scope, camera, placement.axis, pointing);
        PointAt(camera, pointing, opening);
        return true;
    }

    // The lens, or while the scope is raised its ocular, placed off the camera from the gun as placed
    // for this frame; and, in the zoomed world, where its axis points.
    bool MeasureDrawn(const Scope& scope, bool zoomed, AimingOverhaul::Eyepiece::Opening& opening) {
        using namespace AimingOverhaul;
        GunPose::Pose pose;
        if (!GunPose::Placed(pose)) {
            return false;
        }
        const Frame::Camera& camera = Frame::WorldCamera();
        float ocular[3];
        GunPose::ToWorld(pose, scope.ocular, ocular);
        for (int i = 0; i < 3; i++) {
            ocular[i] += g_shift[i];
        }
        Frame::Camera drawn = zoomed ? Wide(camera) : camera;
        std::fill(drawn.position, drawn.position + 3, 0.0f);
        float centre[2];
        float depth;
        if (!OnScreen(drawn, ocular, centre, depth)) {
            return false;
        }
        // How far the eye, at the camera, is off the place on the axis behind the lens it sees through
        // from.
        const float* axis = pose.axes[1];
        const float relief = EyePlace(scope);
        const float place[3] = {ocular[0] - axis[0] * relief, ocular[1] - axis[1] * relief,
                                ocular[2] - axis[2] * relief};
        const float radius = 0.5f * drawn.scaleY * scope.ocularRadius / depth;
        opening = {.x = centre[0],
                   .y = centre[1],
                   .radius = radius,
                   .exitPupil = scope.ExitPupilRadius(),
                   .tanPerRadius = scope.ocularRadius / depth,
                   .widen = drawn.scaleY / camera.scaleY,
                   .free = scope.free};
        EyeAt(place, axis, camera.right, camera.up, opening);
        if (zoomed) {
            float pointing[3];
            SightAxis(scope, camera, axis, pointing);
            PointAt(camera, pointing, opening);
        }
        return true;
    }

    // The ocular on screen as the gun is drawn with the camera unzoomed, while the scope is raised, its
    // placement already moved by the shift.
    bool MeasureRaised(const Placement& placement, const Scope& scope,
                       const AimingOverhaul::Frame::Camera& camera,
                       AimingOverhaul::Eyepiece::Opening& ocular) {
        float centre[2];
        float depth;
        if (!OnScreen(camera, placement.ocular, centre, depth)) {
            return false;
        }
        const float radius = 0.5f * camera.scaleY * scope.ocularRadius / depth;
        ocular = {.x = centre[0],
                  .y = centre[1],
                  .radius = radius,
                  .exitPupil = scope.ExitPupilRadius(),
                  .tanPerRadius = scope.ocularRadius / depth,
                  .widen = 1.0f};
        return true;
    }

    // The scope's reticle, its centre on the lens's, moved against the picture by the eye's parallax,
    // and its edge on the lens's rim. Each corner also carries where it is from the lens's centre,
    // which the shader keeps the reticle within.
    void DrawReticle(IDirect3DDevice9* device, AimingOverhaul::ScreenDraw& draw, const Scope& scope,
                     const AimingOverhaul::Eyepiece::Opening& opening) {
        IDirect3DPixelShader9* shader = g_reticleShader.Get(device);
        IDirect3DTexture9* reticle =
            shader != nullptr ? AimingOverhaul::Eyepiece::ReticleFor(device, scope) : nullptr;
        if (reticle == nullptr) {
            return;
        }
        const float width = static_cast<float>(AimingOverhaul::Frame::Width());
        const float height = static_cast<float>(AimingOverhaul::Frame::Height());
        const float scale = opening.radius * height;
        const float centreX = width / 2.0f + opening.x * height;
        const float centreY = height / 2.0f + opening.y * height;
        // In lens radii, right and down: the reticle goes opposite the eye.
        const float parallax[2] = {-opening.eyeRight * kParallax, opening.eyeUp * kParallax};
        constexpr float kCorners[6][2] = {{-1, 1}, {1, 1}, {1, -1}, {1, -1}, {-1, -1}, {-1, 1}};
        AimingOverhaul::ScreenDraw::Vertex vertices[6];
        for (size_t i = 0; i < 6; i++) {
            const float x = kCorners[i][0];
            const float y = kCorners[i][1];
            vertices[i] = {centreX + (x + parallax[0]) * scale, centreY + (-y + parallax[1]) * scale,
                           (x + 1.0f) / 2.0f, (1.0f - y) / 2.0f, x + parallax[0], -y + parallax[1]};
        }
        const float lit = scope.lit ? 1.0f : 0.0f;
        const float light[4] = {lit * kHalo, lit * kHeat, 0.0f, 0.0f};
        device->SetPixelShaderConstantF(0, light, 1);
        draw.Linear(0);
        device->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);
        device->SetTexture(0, reticle);
        device->SetPixelShader(shader);
        draw.Triangles(vertices, 6);
    }
}

IDirect3DTexture9* AimingOverhaul::Eyepiece::ReticleFor(IDirect3DDevice9* device,
                                                        const Scope& scope) {
    if (g_reticleOwner == device && std::strcmp(g_reticleOf, scope.reticle) == 0) {
        return g_reticle;
    }
    Release(g_reticle);
    g_reticleOwner = device;
    std::strcpy(g_reticleOf, scope.reticle);
    g_reticle = ImageFile::Texture(device, scope.reticle);
    return g_reticle;
}

bool AimingOverhaul::Eyepiece::LensCarried() {
    return LensInHand() != nullptr && Laser::Carried();
}

bool AimingOverhaul::Eyepiece::KeepsSwap(const uint8_t* weapon) {
    return weapon != nullptr && weapon == Scopes::Weapon() && LensInHand() != nullptr;
}

void AimingOverhaul::Eyepiece::OnCameraPlaced(const float eye[3], const float forward[3]) {
    const Scope* scope = LensInHand();
    alignas(16) float m[16];
    if (scope == nullptr || !Laser::Carried() || !Laser::PlacedFrame(m)) {
        g_placements.Clear();
        return;
    }
    Placement placement;
    std::copy(eye, eye + 3, placement.eye);
    std::copy(forward, forward + 3, placement.forward);
    Transform(m, scope->ocular, placement.ocular);
    std::copy(m + 4, m + 7, placement.axis);
    if (!Normalise(placement.axis)) {
        g_placements.Clear();
        return;
    }
    Settle(*scope, m, eye, forward, placement.eyeOff);
    g_placements.Push(placement);
    // How far the gun's axis points off the view, up and left, for the scope to be turned onto it.
    float right[3];
    float up[3];
    if (ViewBasis(forward, right, up)) {
        const float ahead = Dot(placement.axis, forward);
        g_axisPitch = std::atan2(Dot(placement.axis, up), ahead);
        g_axisYaw = -std::atan2(Dot(placement.axis, right), ahead);
    }
}

void AimingOverhaul::Eyepiece::AxisOffView(float& pitch, float& yaw) {
    pitch = g_axisPitch;
    yaw = g_axisYaw;
}

void AimingOverhaul::Eyepiece::Refollow() {
    g_settledFor = nullptr;
}

void AimingOverhaul::Eyepiece::BeforeDepth() {
    std::fill(g_shift, g_shift + 3, 0.0f);
    const Frame::Camera& last = Frame::WorldCamera();
    const Scope* scope = LensInHand();
    // This frame's camera is not known yet, and the gun's own pose moves fast at the end of the raise:
    // the shift is the one that holds the gun farthest from the eye of the placement nearest the last
    // camera's and the newest, so a frame's lag never draws it nearer than its place.
    if (scope != nullptr && last.scaleY > 0.0f) {
        const float share = WeaponDraws::ZoomedFrame() ? 1.0f : Aim::Raised();
        float farthest = -std::numeric_limits<float>::infinity();
        Placement candidate;
        for (const bool newest : {false, true}) {
            if (newest ? g_placements.Newest(candidate) : g_placements.Closest(last, candidate)) {
                float shift[3];
                const float along = KeepRelief(*scope, candidate, share, shift);
                if (along > farthest) {
                    farthest = along;
                    std::copy(shift, shift + 3, g_shift);
                }
            }
        }
    }
    WeaponDraws::SetWideShift(g_shift);
    g_shiftFrame = Frame::Number();
}

void AimingOverhaul::Eyepiece::BeforeColour(IDirect3DDevice9* device) {
    const Frame::Camera& camera = Frame::WorldCamera();
    Placement placement;
    const Scope* scope = LensInHand();
    const bool found = scope != nullptr && g_placements.Nearest(camera, placement);
    // The frame drawn decides, not the game's state, which can be a frame or two ahead of it. The
    // lens is placed from the gun as placed for this camera; the game thread's placement does it
    // where that is not known yet.
    const bool zoomed = WeaponDraws::ZoomedFrame();
    // The gun comes along the view toward its place at the eye's relief with the raise, whole once
    // the world is zoomed, and is kept from the eye's side of it; the camera never moves. Its depth
    // was drawn with the shift worked out then, which its colour keeps.
    if (g_shiftFrame == Frame::Number()) {
        for (int i = 0; found && i < 3; i++) {
            placement.ocular[i] += g_shift[i];
        }
    } else {
        std::fill(g_shift, g_shift + 3, 0.0f);
        if (found) {
            KeepRelief(*scope, placement, zoomed ? 1.0f : Aim::Raised(), g_shift);
        }
        WeaponDraws::SetWideShift(g_shift);
    }
    if (scope == nullptr) {
        return;
    }
    if (MeasureDrawn(*scope, zoomed, g_ocular) ||
        (found && (zoomed ? Measure(placement, *scope, camera, g_ocular)
                          : MeasureRaised(placement, *scope, camera, g_ocular)))) {
        g_ocularFrame = Frame::Number();
    }
    if (!zoomed) {
        return;
    }
    IDirect3DSurface9* target = nullptr;
    if (FAILED(device->GetRenderTarget(0, &target))) {
        return;
    }
    if (g_copy.Take(device, target) != nullptr) {
        g_openFrame = Frame::Number();
    }
    Release(target);
}

void AimingOverhaul::Eyepiece::OnGunPass(const Frame::Pass& pass) {
    const Scope* scope = LensInHand();
    const std::optional<Opening> opening = Open();
    IDirect3DPixelShader9* shader = opening ? g_glassShader.Get(pass.device) : nullptr;
    IDirect3DTexture9* copy = g_copy.Texture();
    if (shader == nullptr || copy == nullptr || scope == nullptr) {
        return;
    }
    const float width = static_cast<float>(Frame::Width());
    const float height = static_cast<float>(Frame::Height());
    const float constants[16] = {
        kPincushion, kFringePerMagnification * Aim::Magnification(), kRimDarkening, 0.0f,
        width / height, opening->x, opening->y, opening->radius,
        scope->tint[0], scope->tint[1], scope->tint[2], 0.0f,
        opening->pictureX * height / width, opening->pictureY, 0.0f, 0.0f,
    };
    IDirect3DDevice9* device = pass.device;
    ScreenDraw draw(device, 0, 4);
    device->SetPixelShaderConstantF(0, constants, 4);
    device->SetTexture(0, copy);
    draw.Linear(0);
    draw.KeepAlpha();
    device->SetPixelShader(shader);
    draw.QuadAround(0.5f * width + opening->x * height, 0.5f * height + opening->y * height,
                    opening->radius * height + 2.0f);
}

void AimingOverhaul::Eyepiece::OnComposite(IDirect3DDevice9* device, IDirect3DSurface9*) {
    g_composedFrame = Frame::Number();
    const Scope* scope = LensInHand();
    const std::optional<Opening> opening = Open();
    if (scope == nullptr || !opening) {
        return;
    }
    ScreenDraw draw(device, 0, 1);
    // The reticle's colour is already multiplied by its cover, and a lit one adds light past it.
    device->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ONE);
    device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    draw.KeepAlpha();
    DrawReticle(device, draw, *scope, *opening);
}

void AimingOverhaul::Eyepiece::OnLateComposite(IDirect3DDevice9* device, IDirect3DSurface9* frame) {
    // The lens's shaders are made with the first frame, and its reticle while its gun is in hand, not as
    // the scope first comes up.
    g_reticleShader.Get(device);
    g_glassShader.Get(device);
    if (const Scope* scope = LensInHand(); scope != nullptr && Laser::Carried()) {
        ReticleFor(device, *scope);
    }
    if (g_composedFrame != Frame::Number()) {
        OnComposite(device, frame);
    }
}

std::optional<AimingOverhaul::Eyepiece::Opening> AimingOverhaul::Eyepiece::Open() {
    if (!Opened() || g_ocularFrame != Frame::Number()) {
        return std::nullopt;
    }
    return g_ocular;
}

bool AimingOverhaul::Eyepiece::Opened() {
    return g_openFrame == Frame::Number() && LensInHand() != nullptr;
}

float AimingOverhaul::Eyepiece::Held() {
    return HeldInHand() ? Aim::Scoped() : 0.0f;
}

float AimingOverhaul::Eyepiece::Holding() {
    return HeldInHand() ? (std::max)(Aim::Raised(), Aim::Scoped()) : 0.0f;
}

bool AimingOverhaul::Eyepiece::SightPoint(const float root[16], float origin[3]) {
    const Scope* scope = LensInHand();
    const float* eye = Aim::Eye();
    if (scope == nullptr || eye == nullptr) {
        return false;
    }
    float ocular[3];
    Transform(root, scope->ocular, ocular);
    float axis[3] = {root[4], root[5], root[6]};
    if (!Normalise(axis)) {
        return false;
    }
    const float back = Dot(ocular, axis) - Dot(eye, axis);
    for (int i = 0; i < 3; i++) {
        origin[i] = ocular[i] - axis[i] * back;
    }
    return true;
}

bool AimingOverhaul::Eyepiece::FreeScope() {
    const Scope* scope = LensInHand();
    return scope != nullptr && scope->free;
}

bool AimingOverhaul::Eyepiece::BarrelUp() {
    const Scope* scope = LensInHand();
    return scope != nullptr && Laser::Carried() && Aim::ScopeUp();
}

std::optional<AimingOverhaul::Eyepiece::Opening> AimingOverhaul::Eyepiece::Planned() {
    const Scope* scope = LensInHand();
    const Frame::Camera& last = Frame::WorldCamera();
    Placement placement;
    if (scope == nullptr || !(last.scaleY > 0.0f) || !g_placements.Closest(last, placement)) {
        return std::nullopt;
    }
    // This frame's camera is not known yet: the game thread's, as found, with the last frame's
    // projection, of which only the screen's proportions are used.
    Frame::Camera camera = last;
    std::copy(placement.eye, placement.eye + 3, camera.position);
    std::copy(placement.forward, placement.forward + 3, camera.direction);
    if (!ViewBasis(camera.direction, camera.right, camera.up)) {
        return std::nullopt;
    }
    float shift[3];
    KeepRelief(*scope, placement, 1.0f, shift);
    Opening opening;
    return Measure(placement, *scope, camera, opening) ? std::optional<Opening>(opening) : std::nullopt;
}

bool AimingOverhaul::Eyepiece::ThroughLens(const Opening& lens, float pixel[2]) {
    const float height = static_cast<float>(Frame::Height());
    pixel[0] += (lens.x - lens.pictureX) * height;
    pixel[1] += (lens.y - lens.pictureY) * height;
    const float fromCentre[2] = {pixel[0] - 0.5f * static_cast<float>(Frame::Width()) - lens.x * height,
                                 pixel[1] - 0.5f * height - lens.y * height};
    return std::hypot(fromCentre[0], fromCentre[1]) <= lens.radius * height;
}

std::optional<AimingOverhaul::Eyepiece::Opening> AimingOverhaul::Eyepiece::Ocular() {
    if (g_ocularFrame != Frame::Number() || LensInHand() == nullptr) {
        return std::nullopt;
    }
    return g_ocular;
}

void AimingOverhaul::Eyepiece::SetEnabled(bool enabled) {
    g_enabled = enabled;
}

void AimingOverhaul::Eyepiece::ReleaseDeviceObjects() {
    g_reticleShader.Release();
    g_glassShader.Release();
    g_copy.Release();
    Release(g_reticle);
    g_reticleOwner = nullptr;
    g_reticleOf[0] = '\0';
    g_openFrame = Frame::kNever;
}
