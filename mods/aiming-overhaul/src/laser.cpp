// The gun's world matrix is the entity's, which sits at the camera in first person, so the emitter and
// the barrel are read from the matrix of the gun's root (Skeleton::GunRoot), in whose space, the
// model's, the emitter's data is. The FRAME node is not there: it sits behind the model's origin.
#include "laser.h"

#include "dunia/entity.h"
#include "dunia/inventory.h"
#include "dunia/light.h"
#include "dunia/world.h"
#include "ease.h"
#include "engine/aim.h"
#include "engine/camera_ring.h"
#include "engine/frame.h"
#include "engine/memory.h"
#include "engine/ray.h"
#include "engine/render_target.h"
#include "engine/screen_draw.h"
#include "engine/shader.h"
#include "engine/skeleton.h"
#include "engine/weapon_draws.h"
#include "eyepiece.h"
#include "fcse_api.h"
#include "math3.h"

#include "laser_beam_ps.h"
#include "laser_dot_ps.h"

#include <algorithm>
#include <cmath>
#include <optional>

namespace {
    using AimingOverhaul::Dot;
    using AimingOverhaul::Frame::Camera;
    using AimingOverhaul::Normalise;

    // How far the beam is followed, in metres.
    constexpr float kRange = 300.0f;
    // The dot's diameter at the emitter and how fast it grows, in metres and radians; the least its
    // glare is drawn, in pixels across.
    constexpr float kSpotMetres = 0.002f;
    constexpr float kDivergence = 0.0005f;
    constexpr float kLeastPixels = 2.5f;
    // How bright the dot is against a sunlit surface at its smallest, and the most.
    constexpr float kPower = 7.0f;
    constexpr float kMostSignal = 6.0f;
    // Out to this, in metres, the dot is at full strength; past it, its light and glare fall as the
    // distance to the power -1.5.
    constexpr float kFullMetres = 20.0f;
    // The beam's strength, day and night, and how wide it is drawn, in pixels.
    constexpr float kBeamStrength = 0.05f;
    constexpr float kBeamPixels = 3.0f;
    // The dot as the world lights it: one of the engine's spot lights along the barrel, as narrow as
    // the dot, red, fading over its range and casting shadows, so it stops at the first thing in its
    // way, a grass blade among them. Its cone in radians, out to the edge and in to full strength.
    constexpr float kLightRange = 150.0f;
    constexpr float kLightIntensity = 40.0f;
    constexpr float kLightOuter = 0.0025f;
    constexpr float kLightInner = 0.001f;
    // The dot's colour: red, or green where the gun's data says so; the shader's tint is the same hue.
    constexpr float kRedTint[3] = {1.0f, 0.04f, 0.03f};
    constexpr float kGreenTint[3] = {0.06f, 1.0f, 0.05f};
    // A RealTree takes any light near it whole, cone or not, so the dot's light keeps off trees: its
    // group is the game's own lights' (0x80) and bit 8, by which the engine's light picking for a
    // RealTree batch (group 0x89, its bit 3 in no other mask seen) leaves it out. Grass refused a light
    // marked with bit 10 or above.
    constexpr uint32_t kGameLights = 0x80;
    constexpr uint32_t kDotMark = 0x00000100;
    constexpr uint32_t kTreeBit = 0x08;
    // The sun's height, the Z of its direction, at and below which the dot is at its night strength, and
    // at and above which it is at its day share of it.
    constexpr float kDarkSun = -0.05f;
    constexpr float kBrightSun = 0.35f;
    constexpr float kDayShare = 0.33f;
    // A beam is cut where it comes within this of the camera's plane.
    constexpr float kNearest = 0.1f;
    // The frame around the dot that its washing out is read from, in pixels square, and the copy's size.
    constexpr LONG kAround = 16;
    constexpr UINT kCopySize = 4;

    // One game frame's beam: the camera it was found with, where it starts, where it ends, whether it
    // ended on something, and how far.
    struct Beam {
        float eye[3];
        float forward[3];
        float emitter[3];
        float end[3];
        bool hit;
        float distance;
    };

    // The engine's scene lights, and the dot's own, none before it is first lit.
    Dunia::CSceneObjectContainer::Lights g_lights;
    bool g_lightsFound = false;
    Dunia::CSceneObjectContainer::Handle g_light{-1, -1};

    // The engine's light picking for a draw: of the frame's light slots, those whose type and group
    // share a bit with `types` and `group` and that reach it, as bits of `chosen` by slot, `count` of
    // them. A slot is 0x6D0 bytes, its light's group at +8.
    using PickLightsFn = void(__cdecl*)(uint32_t* chosen, uint32_t* count, uint32_t group, uint32_t a4,
                                        uint32_t bounds, uint32_t most, uint32_t flags, uint32_t types,
                                        uint8_t* slots, uint32_t slotCount);
    FCSE::Relocation<PickLightsFn> PickLights{FCSE::Uplay(0x00383900)};
    constexpr size_t kSlotSize = 0x6D0;
    constexpr size_t kSlotGroup = 0x08;
    PickLightsFn g_pickLights = nullptr;

    void __cdecl PickLightsDetour(uint32_t* chosen, uint32_t* count, uint32_t group, uint32_t a4,
                                  uint32_t bounds, uint32_t most, uint32_t flags, uint32_t types,
                                  uint8_t* slots, uint32_t slotCount) {
        g_pickLights(chosen, count, group, a4, bounds, most, flags, types, slots, slotCount);
        if ((group & kTreeBit) == 0) {
            return;
        }
        for (uint32_t i = 0; i < slotCount && i < 32; i++) {
            const uint32_t bit = 1u << i;
            if ((*chosen & bit) != 0 &&
                (AimingOverhaul::Field<uint32_t>(slots + i * kSlotSize, kSlotGroup) & kDotMark) != 0) {
                *chosen &= ~bit;
                --*count;
            }
        }
    }

    // The weapon in hand's laser, as read, and where the gun is carried.
    uint8_t* g_weapon = nullptr;
    void* g_entity = nullptr;
    bool g_on = false;
    bool g_green = false;
    float g_emitter[3] = {};
    bool g_carried = false;
    AimingOverhaul::CameraRing<Beam> g_beams;

    const float* Tint() { return g_green ? kGreenTint : kRedTint; }

    AimingOverhaul::PixelShader g_dotShader{"laser dot", g_laserDotPixelShader};
    AimingOverhaul::PixelShader g_beamShader{"laser beam", g_laserBeamPixelShader};
    // The gun's graphic component, looked up the first time a matrix is asked for after Follow.
    uint8_t* g_graphic = nullptr;
    // The root matrix as of the last camera placement, and whether it was read.
    alignas(16) float g_placedFrame[16];
    bool g_placedRead = false;
    bool g_placedFound = false;

    AimingOverhaul::Target g_behind;
    IDirect3DDevice9* g_owner = nullptr;
    // The frame surface the copy's size was read from, its format and size.
    IDirect3DSurface9* g_frameOf = nullptr;
    D3DSURFACE_DESC g_frameDesc = {};
    bool g_refused = false;

    // The share of the dot's strength left at `distance` metres.
    float Fade(float distance) {
        const float closeness = distance > kFullMetres ? kFullMetres / distance : 1.0f;
        return closeness * std::sqrt(closeness);
    }

    // The laser as the player sees it: fitted, and not while aiming down the sights or a scope.
    bool Lit() { return g_on && !AimingOverhaul::Aim::Aiming(); }

    // The share of the dot's, glare's and beam's strength the light of the day leaves: all of it at
    // night, a third in full day, eased between by the sun's height.
    float Daylight() {
        const float day = std::clamp((Dunia::CDynamicEnvironmentManager::SunHeight() - kDarkSun) /
                                         (kBrightSun - kDarkSun), 0.0f, 1.0f);
        return 1.0f - (1.0f - kDayShare) * AimingOverhaul::Ease(day);
    }

    uint8_t* Graphic() {
        if (g_graphic == nullptr && g_entity != nullptr) {
            g_graphic = AimingOverhaul::Component(g_entity, Dunia::CGraphicComponent::kClassId);
        }
        return g_graphic;
    }

    bool NodeMatrix(int32_t node, float m[16]) {
        return node >= 0 && Dunia::CGraphicComponent::GetNodeWorldMatrix && Graphic() != nullptr &&
               Dunia::CGraphicComponent::GetNodeWorldMatrix(Graphic(), nullptr, node, m);
    }

    bool RootMatrix(float m[16]) {
        uint8_t* skeleton = AimingOverhaul::Skeleton::OfGraphic(Graphic());
        return skeleton != nullptr && NodeMatrix(AimingOverhaul::Skeleton::GunRoot(skeleton), m);
    }

    // The gun's root's place and barrel in the world, from its root matrix `m`: the emitter and the
    // unit vector along the gun's +y.
    bool Gun(const float m[16], float emitter[3], float barrel[3]) {
        AimingOverhaul::Transform(m, g_emitter, emitter);
        std::copy(m + 4, m + 7, barrel);
        return AimingOverhaul::Normalise(barrel);
    }

    // The dot's light from `emitter` along the unit `barrel`, `up` across it, at `strength` of its
    // full intensity, made the first time; or, where `lit` is false, put out.
    void LightDot(bool lit, const float emitter[3], const float barrel[3], const float up[3],
                  float strength = 1.0f) {
        namespace Light = Dunia::CSceneLight;
        using AimingOverhaul::Field;
        if (!g_lightsFound || (!lit && g_light.index == -1)) {
            return;
        }
        const bool made = g_light.index != -1;
        if (!made) {
            g_lights.create(g_lights.container, &g_light, false);
        }
        uint8_t* light = g_lights.modify(g_lights.container, &g_light, true);
        if (light == nullptr) {
            return;
        }
        Field<uint8_t>(light, Light::kEnabled) = lit ? 1 : 0;
        if (!lit) {
            return;
        }
        if (!made) {
            Field<int32_t>(light, Light::kType) = Light::kSpot;
            Field<float>(light, Light::kRange) = kLightRange;
            Field<uint8_t>(light, Light::kCastShadow) = 1;
            Field<float>(light, Light::kShadowFactor) = 1.0f;
            Field<float>(light, Light::kOuterAngle) = kLightOuter;
            Field<float>(light, Light::kInnerAngle) = kLightInner;
            Field<uint32_t>(light, Light::kLightGroup) = kGameLights | kDotMark;
        }
        std::copy_n(Tint(), 3, &Field<float>(light, Light::kColour));
        Field<float>(light, Light::kIntensity) = kLightIntensity * strength;
        std::copy_n(emitter, 3, &Field<float>(light, Light::kPosition));
        std::copy_n(barrel, 3, &Field<float>(light, Light::kDirection));
        std::copy_n(up, 3, &Field<float>(light, Light::kUp));
    }

    // A point's depth along the camera and its pixel; false behind the camera's near plane.
    bool Project(const Camera& camera, const float point[3], float pixel[2], float& depth) {
        return AimingOverhaul::Frame::Project(camera, point, pixel, depth, kNearest);
    }

    // The part of the segment from `a` to `b` in front of the camera's near plane, or false for none.
    bool ClipToView(const Camera& camera, float a[3], float b[3]) {
        const auto depth = [&](const float p[3]) {
            const float rel[3] = {p[0] - camera.position[0], p[1] - camera.position[1],
                                  p[2] - camera.position[2]};
            return Dot(rel, camera.direction);
        };
        const float da = depth(a);
        const float db = depth(b);
        if (da < kNearest && db < kNearest) {
            return false;
        }
        float* behind = da < kNearest ? a : (db < kNearest ? b : nullptr);
        if (behind != nullptr) {
            const float* ahead = behind == a ? b : a;
            const float t = (kNearest - depth(behind)) / (depth(ahead) - depth(behind));
            for (int i = 0; i < 3; i++) {
                behind[i] += (ahead[i] - behind[i]) * t;
            }
        }
        return true;
    }

    // The frame around `centre`, shrunk into a small texture of our own for the shader to read how
    // bright the dot's surroundings are; null where the device will not.
    IDirect3DTexture9* CopyAround(IDirect3DDevice9* device, IDirect3DSurface9* frame,
                                  const float centre[2]) {
        if (g_owner != device || g_frameOf != frame) {
            g_frameOf = frame;
            const D3DFORMAT before = g_frameDesc.Format;
            frame->GetDesc(&g_frameDesc);
            if (g_owner != device || g_frameDesc.Format != before) {
                AimingOverhaul::Release(g_behind);
            }
        }
        if (g_behind.texture == nullptr) {
            if (g_refused && g_owner == device) {
                return nullptr;
            }
            g_owner = device;
            if (FAILED(AimingOverhaul::CreateTarget(device, kCopySize, kCopySize,
                                                    g_frameDesc.Format, g_behind))) {
                AimingOverhaul::Release(g_behind);
                g_refused = true;
                FCSE::Logf("laser: the device refused a small copy of format %d",
                           g_frameDesc.Format);
                return nullptr;
            }
        }
        const LONG left = std::clamp(static_cast<LONG>(centre[0]) - kAround / 2, 0L,
                                     static_cast<LONG>(g_frameDesc.Width) - kAround);
        const LONG top = std::clamp(static_cast<LONG>(centre[1]) - kAround / 2, 0L,
                                    static_cast<LONG>(g_frameDesc.Height) - kAround);
        const RECT source = {left, top, left + kAround, top + kAround};
        return SUCCEEDED(device->StretchRect(frame, &source, g_behind.surface, nullptr, D3DTEXF_LINEAR))
                   ? g_behind.texture
                   : nullptr;
    }

    // A vertex at pixel (x, y) with `u` and `v`, and the pixel's place on the screen, zero to one, for
    // the gun's depth to be read at.
    AimingOverhaul::ScreenDraw::Vertex OnScreen(float x, float y, float u, float v) {
        return {x, y, u, v, x / static_cast<float>(AimingOverhaul::Frame::Width()),
                y / static_cast<float>(AimingOverhaul::Frame::Height())};
    }

    // The beam as a strip from pixel `a` to `b`, `u` running along it and `v` across.
    void DrawBeam(AimingOverhaul::ScreenDraw& draw, IDirect3DDevice9* device, const float a[2],
                  const float b[2], float strength) {
        float along[2] = {b[0] - a[0], b[1] - a[1]};
        const float length = std::hypot(along[0], along[1]);
        if (length < 2.0f) {
            return;
        }
        const float half = kBeamPixels * 0.5f;
        const float nx = -along[1] / length * half;
        const float ny = along[0] / length * half;
        const float constants[4] = {0.0f, 0.0f, 0.0f, strength};
        device->SetPixelShaderConstantF(0, constants, 1);
        const AimingOverhaul::ScreenDraw::Vertex vertices[6] = {
            OnScreen(a[0] - nx, a[1] - ny, 0, -1), OnScreen(a[0] + nx, a[1] + ny, 0, 1),
            OnScreen(b[0] + nx, b[1] + ny, 1, 1),  OnScreen(b[0] + nx, b[1] + ny, 1, 1),
            OnScreen(b[0] - nx, b[1] - ny, 1, -1), OnScreen(a[0] - nx, a[1] - ny, 0, -1),
        };
        draw.Triangles(vertices, 6);
    }

    // Down a scope whose picture is in its lens, the dot is seen only through the lens, where the
    // lens shows that part of the zoomed world.
    void DrawDot(AimingOverhaul::ScreenDraw& draw, IDirect3DDevice9* device, const Camera& camera,
                 const Beam& beam, IDirect3DSurface9* frame, IDirect3DPixelShader9* shader,
                 const std::optional<AimingOverhaul::Eyepiece::Opening>& lens) {
        float pixel[2];
        float depth;
        if (!beam.hit || !Project(camera, beam.end, pixel, depth)) {
            return;
        }
        if (lens && !AimingOverhaul::Eyepiece::ThroughLens(*lens, pixel)) {
            return;
        }
        const float diameter = kSpotMetres + kDivergence * beam.distance;
        const float perMetre = camera.scaleX * 0.5f * static_cast<float>(AimingOverhaul::Frame::Width()) / depth;
        const float radius = (std::max)(0.5f * diameter * perMetre, 0.5f * kLeastPixels);
        const float reach = radius * 6.0f + 3.0f;
        if (pixel[0] < -reach || pixel[1] < -reach ||
            pixel[0] > static_cast<float>(AimingOverhaul::Frame::Width()) + reach ||
            pixel[1] > static_cast<float>(AimingOverhaul::Frame::Height()) + reach) {
            return;
        }
        IDirect3DTexture9* behind = CopyAround(device, frame, pixel);
        if (behind == nullptr) {
            return;
        }
        const float signal = (std::min)(kPower * kSpotMetres / diameter, kMostSignal);
        const float constants[4] = {radius, signal * Daylight(),
                                    static_cast<float>(AimingOverhaul::Frame::Number() % 1024),
                                    Fade(beam.distance)};
        device->SetPixelShaderConstantF(0, constants, 1);
        device->SetTexture(0, behind);
        device->SetPixelShader(shader);
        constexpr float kCorners[6][2] = {{-1, -1}, {1, -1}, {1, 1}, {1, 1}, {-1, 1}, {-1, -1}};
        AimingOverhaul::ScreenDraw::Vertex vertices[6];
        for (size_t i = 0; i < 6; i++) {
            const float dx = kCorners[i][0] * reach;
            const float dy = kCorners[i][1] * reach;
            const AimingOverhaul::ScreenDraw::Vertex at = OnScreen(pixel[0] + dx, pixel[1] + dy, 0, 0);
            vertices[i] = {at.x, at.y, at.s, at.t, dx, dy};
        }
        draw.Triangles(vertices, 6);
    }
}

void AimingOverhaul::Laser::Follow(uint8_t* weapon) {
    g_weapon = weapon;
    g_entity = EntityOf(weapon);
    g_graphic = nullptr;
    g_on = false;
    g_green = false;
    if (g_entity == nullptr) {
        return;
    }
    const FCSE_EntityDataAPI* data = FCSE::ApiPointer()->EntityData;
    int32_t on = 0;
    data->GetInt(g_entity, "AimingOverhaul.Laser", &on);
    g_emitter[0] = g_emitter[1] = g_emitter[2] = 0.0f;
    data->GetFloat(g_entity, "AimingOverhaul.LaserX", &g_emitter[0]);
    data->GetFloat(g_entity, "AimingOverhaul.LaserY", &g_emitter[1]);
    data->GetFloat(g_entity, "AimingOverhaul.LaserZ", &g_emitter[2]);
    int32_t green = 0;
    data->GetInt(g_entity, "AimingOverhaul.LaserGreen", &green);
    g_green = green != 0;
    g_on = on != 0;
}

bool AimingOverhaul::Laser::PlacedFrame(float m[16]) {
    if (!g_placedRead) {
        g_placedRead = true;
        g_placedFound = RootMatrix(g_placedFrame);
    }
    if (g_placedFound) {
        std::copy(g_placedFrame, g_placedFrame + 16, m);
    }
    return g_placedFound;
}

void AimingOverhaul::Laser::SetCarried(bool carried) {
    g_carried = carried;
}

bool AimingOverhaul::Laser::Carried() {
    return g_carried;
}

void AimingOverhaul::Laser::OnCameraPlaced(const float eye[3], const float forward[3]) {
    g_placedRead = false;
    Beam beam = {};
    float barrel[3];
    alignas(16) float root[16];
    if (!Lit() || !g_carried || !PlacedFrame(root) || !Gun(root, beam.emitter, barrel)) {
        g_beams.Clear();
        LightDot(false, nullptr, nullptr, nullptr);
        return;
    }
    std::copy(eye, eye + 3, beam.eye);
    std::copy(forward, forward + 3, beam.forward);
    beam.distance = Ray::Cast(beam.emitter, barrel, kRange);
    beam.hit = beam.distance < kRange - 0.01f;
    for (int i = 0; i < 3; i++) {
        beam.end[i] = beam.emitter[i] + barrel[i] * beam.distance;
    }
    g_beams.Push(beam);
    float up[3] = {root[8], root[9], root[10]};
    if (Normalise(up)) {
        LightDot(true, beam.emitter, barrel, up, Fade(beam.distance) * Daylight());
    }
}

void AimingOverhaul::Laser::Install() {
    g_lightsFound = Dunia::CSceneObjectContainer::FindLights(g_lights);
    if (!g_lightsFound) {
        FCSE::ApiPointer()->Log("laser: the engine's scene lights were not found, so the dot lights "
                                "nothing in the world");
    }
    if (!Hook(PickLights.address(), &PickLightsDetour, &g_pickLights)) {
        FCSE::ApiPointer()->Log("laser: the engine's light picking cannot be hooked, so the dot's light "
                                "tints the trees near it");
    }
}

void AimingOverhaul::Laser::Forget() {
    if (g_light.index != -1) {
        Dunia::CSceneObjectContainer::DestroyObject(g_lights.container, g_light.index, g_light.generation);
        g_light = {-1, -1};
    }
}

bool AimingOverhaul::Laser::MoveShot(uint8_t* strategy, const float look[3], float origin[3],
                                     float direction[3]) {
    namespace Strategy = Dunia::CWeaponFireBulletStrategy;
    if (!(Lit() || Eyepiece::BarrelUp()) || !g_carried || strategy == nullptr ||
        Field<uint8_t*>(strategy, Strategy::kWeapon) != g_weapon) {
        return false;
    }
    alignas(16) float muzzle[16];
    float barrel[3];
    float emitter[3];
    alignas(16) float root[16];
    if (!NodeMatrix(Field<int32_t>(strategy, Strategy::kMuzzleNode), muzzle) ||
        !RootMatrix(root) || !Gun(root, emitter, barrel)) {
        return false;
    }
    // The game's spread is how far its shot went from the view; it is put on the barrel, unless it is
    // more than a few degrees, which is not spread.
    float spread[3] = {direction[0] - look[0], direction[1] - look[1], direction[2] - look[2]};
    const float size = std::sqrt(Dot(spread, spread));
    const float keep = size < 0.1f ? 1.0f : 0.0f;
    // Down a scope the gun moves freely the shot starts on its axis, at the eye, and goes along it: the
    // line the reticle's centre is on. Else it leaves the muzzle.
    float sight[3];
    const bool scoped = Eyepiece::BarrelUp() && Eyepiece::SightPoint(root, sight);
    for (int i = 0; i < 3; i++) {
        origin[i] = scoped ? sight[i] : muzzle[12 + i];
        direction[i] = barrel[i] + spread[i] * keep;
    }
    Normalise(direction);
    return true;
}

void AimingOverhaul::Laser::OnComposite(IDirect3DDevice9* device, IDirect3DSurface9* frame) {
    const Camera& camera = Frame::WorldCamera();
    Beam best;
    if (!g_beams.Nearest(camera, best)) {
        return;
    }
    IDirect3DPixelShader9* dot = g_dotShader.Get(device);
    IDirect3DPixelShader9* beam = g_beamShader.Get(device);
    if (dot == nullptr || beam == nullptr) {
        return;
    }
    ScreenDraw draw(device, 0, 2);
    draw.Premultiplied();
    draw.Linear(0);
    const std::optional<Eyepiece::Opening> lens = Eyepiece::Open();
    // Down the sights the gun hides what is behind it. Down a scope whose picture is in its lens the
    // gun's depth is of it zoomed, so there the lens alone decides.
    WeaponDraws::Depth gun = {};
    const bool masked = !lens && WeaponDraws::GunDepth(gun);
    const float hidden[4] = {masked ? 1.0f : 0.0f, masked ? 0.5f / static_cast<float>(gun.width) : 0.0f,
                             masked ? 0.5f / static_cast<float>(gun.height) : 0.0f, 0.0f};
    device->SetPixelShaderConstantF(1, hidden, 1);
    const float* tint = Tint();
    const float tinted[4] = {tint[0], tint[1], tint[2], 0.0f};
    device->SetPixelShaderConstantF(2, tinted, 1);
    device->SetTexture(1, masked ? gun.texture : nullptr);
    // The beam leaves the gun as the gun is drawn.
    Camera seen = camera;
    if (lens) {
        seen.scaleX *= lens->widen;
        seen.scaleY *= lens->widen;
    }
    float a[3];
    float b[3];
    std::copy(best.emitter, best.emitter + 3, a);
    std::copy(best.end, best.end + 3, b);
    float pa[2];
    float pb[2];
    float depth;
    if (ClipToView(seen, a, b) && Project(seen, a, pa, depth) && Project(seen, b, pb, depth)) {
        device->SetPixelShader(beam);
        DrawBeam(draw, device, pa, pb, kBeamStrength * Daylight());
    }
    DrawDot(draw, device, camera, best, frame, dot, lens);
}

void AimingOverhaul::Laser::ReleaseDeviceObjects() {
    g_dotShader.Release();
    g_beamShader.Release();
    AimingOverhaul::Release(g_behind);
    g_owner = nullptr;
    g_refused = false;
}
