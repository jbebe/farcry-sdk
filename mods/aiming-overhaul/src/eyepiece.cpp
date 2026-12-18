// The lens is the scope's ocular placed off the camera from the gun as its colour pass drew it, at the
// aim's field of view; the picture in it is the zoomed world copied before the gun's colour pass lays
// anything over it, at its middle, where a shot goes, or where a free scope points.
#include "eyepiece.h"

#include "dunia/inventory.h"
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

#include "eyepiece_reticle_ps.h"
#include "glass_ps.h"

#include <array>
#include <atomic>
#include <cmath>
#include <cstring>
#include <map>
#include <string>

namespace {
    using AimingOverhaul::Field;
    using AimingOverhaul::Scopes::Scope;

    // The glass, at the lens's rim: how far the view is pulled in, how far red and blue part from
    // green for each time the scope magnifies, and how much the view darkens; and what the coating
    // lets through, a little less light with a faint green.
    constexpr float kPincushion = 0.12f;
    constexpr float kFringePerMagnification = 0.004f;
    constexpr float kRimDarkening = 0.5f;
    constexpr float kTint[3] = {0.92f, 0.96f, 0.93f};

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
    // The radius of the circle behind the ocular the eye has to be in to see through the scope, in
    // metres.
    constexpr float kExitPupil = 0.004f;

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

    // How far behind the lens the eye sees it fill kLensShare of the screen's height, in metres.
    float EyeRelief(const Scope& scope) {
        return scope.ocularRadius * AimingOverhaul::Aim::AimScaleY() / kLensShare;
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
        if (!AimingOverhaul::Aim::ScopeUp()) {
            return;
        }
        // On the scope's axis, as far behind the lens as fills the eye's view with its apparent field.
        const float place[3] = {scope.ocular[0], scope.ocular[1] - EyeRelief(scope), scope.ocular[2]};
        float target[3];
        AimingOverhaul::Transform(m, place, target);
        const float miss[3] = {target[0] - eye[0], target[1] - eye[1], target[2] - eye[2]};
        constexpr float kUp[3] = {0.0f, 0.0f, 1.0f};
        float right[3];
        AimingOverhaul::Cross(forward, kUp, right);
        if (!AimingOverhaul::Normalise(right)) {
            return;
        }
        float up[3];
        AimingOverhaul::Cross(right, forward, up);
        const float along[3] = {AimingOverhaul::Dot(miss, right), AimingOverhaul::Dot(miss, forward),
                                AimingOverhaul::Dot(miss, up)};
        eyeOff[0] = -along[0];
        eyeOff[1] = -along[2];
        const float distance = std::sqrt(AimingOverhaul::Dot(along, along));
        if (!g_firstSettled && distance < kSettled) {
            g_firstSettled = true;
        }
        const float share = g_firstSettled ? kSettling : kFirstSettling;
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

    // The lens on screen for this frame's camera, from the game thread's placement.
    bool Measure(const Placement& placement, const AimingOverhaul::Frame::Camera& camera,
                 AimingOverhaul::Eyepiece::Opening& opening) {
        const AimingOverhaul::Frame::Camera wide = Wide(camera);
        float centre[2];
        float depth;
        if (!OnScreen(wide, placement.ocular, centre, depth)) {
            return false;
        }
        opening = {.x = centre[0],
                   .y = centre[1],
                   .radius = 0.5f * kLensShare,
                   .eyeOffX = placement.eyeOff[0] / kExitPupil,
                   .eyeOffY = -placement.eyeOff[1] / kExitPupil,
                   .widen = wide.scaleY / camera.scaleY};
        return true;
    }

    // The lens, or while the scope is raised its ocular, placed off the camera from the gun as drawn
    // this frame; and for a scope the gun moves freely, where its axis points in the zoomed world.
    bool MeasureDrawn(const Scope& scope, bool zoomed, AimingOverhaul::Eyepiece::Opening& opening) {
        using namespace AimingOverhaul;
        GunPose::Pose pose;
        if (!GunPose::Drawn(pose)) {
            return false;
        }
        const Frame::Camera& camera = Frame::WorldCamera();
        float ocular[3];
        GunPose::ToWorld(pose, scope.ocular, ocular);
        for (int i = 0; i < 3 && zoomed; i++) {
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
        const float relief = EyeRelief(scope);
        const float place[3] = {ocular[0] - axis[0] * relief, ocular[1] - axis[1] * relief,
                                ocular[2] - axis[2] * relief};
        opening = {.x = centre[0],
                   .y = centre[1],
                   .radius = zoomed ? 0.5f * kLensShare
                                    : 0.5f * drawn.scaleY * scope.ocularRadius / depth,
                   .eyeOffX = -Dot(place, camera.right) / kExitPupil,
                   .eyeOffY = Dot(place, camera.up) / kExitPupil,
                   .widen = drawn.scaleY / camera.scaleY,
                   .free = scope.free};
        const float ahead = Dot(axis, camera.direction);
        if (zoomed && scope.free && ahead > 0.0f) {
            opening.pictureX = 0.5f * camera.scaleX * Dot(axis, camera.right) / ahead *
                               static_cast<float>(Frame::Width()) / static_cast<float>(Frame::Height());
            opening.pictureY = -0.5f * camera.scaleY * Dot(axis, camera.up) / ahead;
        }
        return true;
    }

    // The ocular on screen as the gun is drawn with the camera unzoomed, while the scope is raised.
    bool MeasureRaised(const Placement& placement, const Scope& scope,
                       const AimingOverhaul::Frame::Camera& camera,
                       AimingOverhaul::Eyepiece::Opening& ocular) {
        float centre[2];
        float depth;
        if (!OnScreen(camera, placement.ocular, centre, depth)) {
            return false;
        }
        ocular = {.x = centre[0],
                  .y = centre[1],
                  .radius = 0.5f * camera.scaleY * scope.ocularRadius / depth,
                  .widen = 1.0f};
        return true;
    }

    // The scope's reticle, its centre on the lens's and its edge on the lens's rim. Each corner also
    // carries where it is from the lens's centre, which the shader keeps the reticle within.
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
        constexpr float kCorners[6][2] = {{-1, 1}, {1, 1}, {1, -1}, {1, -1}, {-1, -1}, {-1, 1}};
        AimingOverhaul::ScreenDraw::Vertex vertices[6];
        for (size_t i = 0; i < 6; i++) {
            const float x = kCorners[i][0];
            const float y = kCorners[i][1];
            vertices[i] = {centreX + x * scale, centreY - y * scale, (x + 1.0f) / 2.0f,
                           (1.0f - y) / 2.0f, x, -y};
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
}

void AimingOverhaul::Eyepiece::Refollow() {
    g_settledFor = nullptr;
    GunPose::Forget();
}

void AimingOverhaul::Eyepiece::BeforeColour(IDirect3DDevice9* device) {
    std::fill(g_shift, g_shift + 3, 0.0f);
    WeaponDraws::SetWideShift(g_shift);
    const Frame::Camera& camera = Frame::WorldCamera();
    Placement placement;
    const Scope* scope = LensInHand();
    const bool found = scope != nullptr && g_placements.Nearest(camera, placement);
    // The frame drawn decides, not the game's state, which can be a frame or two ahead of it. The
    // game thread's placement places the lens until the gun as drawn does, after its colour pass.
    if (!WeaponDraws::ZoomedFrame()) {
        if (found && MeasureRaised(placement, *scope, camera, g_ocular)) {
            g_ocularFrame = Frame::Number();
        }
        return;
    }
    if (scope == nullptr) {
        return;
    }
    if (found) {
        // The gun moved along the view to keep the eye its distance behind the lens, whatever the
        // gun's own animation does: a shot's throws it back at the eye faster than the eye can settle.
        const float back = EyeRelief(*scope);
        float along = 0.0f;
        for (int i = 0; i < 3; i++) {
            along += (placement.eye[i] - placement.ocular[i] + placement.axis[i] * back) *
                     placement.forward[i];
        }
        for (int i = 0; i < 3; i++) {
            g_shift[i] = placement.forward[i] * along;
            placement.ocular[i] += g_shift[i];
        }
        WeaponDraws::SetWideShift(g_shift);
        if (Measure(placement, camera, g_ocular)) {
            g_ocularFrame = Frame::Number();
        }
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
    const bool zoomed = WeaponDraws::ZoomedFrame();
    if (scope != nullptr && (!zoomed || g_openFrame == Frame::Number()) && MeasureDrawn(*scope, zoomed, g_ocular)) {
        g_ocularFrame = Frame::Number();
    }
    const std::optional<Opening> opening = Open();
    IDirect3DPixelShader9* shader = opening ? g_glassShader.Get(pass.device) : nullptr;
    IDirect3DTexture9* copy = g_copy.Texture();
    if (shader == nullptr || copy == nullptr) {
        return;
    }
    const float width = static_cast<float>(Frame::Width());
    const float height = static_cast<float>(Frame::Height());
    const float constants[16] = {
        kPincushion, kFringePerMagnification * Aim::Magnification(), kRimDarkening, 0.0f,
        width / height, opening->x, opening->y, opening->radius,
        kTint[0], kTint[1], kTint[2], 0.0f,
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
    if (g_composedFrame != Frame::Number()) {
        OnComposite(device, frame);
    }
    const Frame::Camera& camera = Frame::WorldCamera();
    if (camera.frame == Frame::Number() && camera.scaleY > 0.0f && !Aim::Aiming()) {
        Aim::SetUnaimedScale(camera.scaleY);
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
    const Scope* scope = LensInHand();
    return scope != nullptr && !scope->free && Laser::Carried() ? Aim::Scoped() : 0.0f;
}

bool AimingOverhaul::Eyepiece::FreeUp() {
    const Scope* scope = LensInHand();
    return scope != nullptr && scope->free && Laser::Carried() && Aim::ScopeUp();
}

std::optional<AimingOverhaul::Eyepiece::Opening> AimingOverhaul::Eyepiece::LastOpen() {
    if (g_openFrame + 1 != Frame::Number() || LensInHand() == nullptr) {
        return std::nullopt;
    }
    return g_ocular;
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
