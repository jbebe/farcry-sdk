// The sight's window is the window's corners placed off the camera from the gun as its colour pass drew
// it, and projected with the camera the frame is drawn with. The dot is where the sight points: the
// view's own direction, the screen's middle, turned with the gun as a turn swings it about its middle.
#include "holo.h"

#include "engine/aim.h"
#include "engine/camera_ring.h"
#include "engine/com.h"
#include "engine/frame.h"
#include "engine/screen_draw.h"
#include "engine/shader.h"
#include "eyepiece.h"
#include "gun_pose.h"
#include "inertia.h"
#include "laser.h"
#include "math3.h"

#include "holo_ps.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace {
    // A holo's reticle image spans 16 minutes of arc, its red dot 3 in the middle of it; the dot is
    // drawn never under kLeastDotPixels across, as the eye sees a lit dot.
    constexpr float kImageMinutes = 16.0f;
    constexpr float kDotMinutes = 3.0f;
    constexpr float kLeastDotPixels = 2.5f;
    constexpr float kMinute = std::numbers::pi_v<float> / (180.0f * 60.0f);

    AimingOverhaul::PixelShader g_shader{"holo reticle", g_holoPixelShader};

    // The window as the game thread found it: the camera it was found with, its corners in the world,
    // and how far the gun was turned about its middle, radians left and up.
    struct Window {
        float eye[3];
        float forward[3];
        float corners[4][3];
        float turn[2];
    };
    AimingOverhaul::CameraRing<Window> g_windows;

    // What the frame shows: the window's corners and the reticle's centre in pixels, y down, and its
    // half size.
    struct Placed {
        float corners[4][2];
        float centre[2];
        float half;
    };

    // The nearest the window's corners are drawn to the camera's plane, in metres.
    constexpr float kNearest = 0.02f;

    // The window's corners in the gun's model space.
    void Corners(const AimingOverhaul::Scopes::Scope::Window& w, float corners[4][3]) {
        const float sides[4][2] = {{-1.0f, 1.0f}, {1.0f, 1.0f}, {1.0f, -1.0f}, {-1.0f, -1.0f}};
        for (int i = 0; i < 4; i++) {
            corners[i][0] = w.x + sides[i][0] * w.halfWidth;
            corners[i][1] = w.y;
            corners[i][2] = w.z + sides[i][1] * w.halfHeight;
        }
    }

    // Works out what the window puts on the screen; false when a corner is behind the camera.
    bool Place(const AimingOverhaul::Frame::Camera& camera, const Window& window, Placed& placed) {
        float depth;
        for (int i = 0; i < 4; i++) {
            if (!AimingOverhaul::Frame::Project(camera, window.corners[i], placed.corners[i], depth,
                                                kNearest)) {
                return false;
            }
        }
        // The dot is the sight's direction at infinity: the view's own, the middle of the screen, as
        // far off it as the gun is turned.
        const float width = static_cast<float>(AimingOverhaul::Frame::Width());
        const float height = static_cast<float>(AimingOverhaul::Frame::Height());
        const float pixels = 0.5f * width / std::tan(0.5f * AimingOverhaul::Aim::Fov());
        placed.centre[0] = 0.5f * width - std::tan(window.turn[0]) * pixels;
        placed.centre[1] = 0.5f * height - std::tan(window.turn[1]) * pixels;
        placed.half = (std::max)(std::tan(0.5f * kImageMinutes * kMinute) * pixels,
                                 0.5f * kLeastDotPixels * kImageMinutes / kDotMinutes);
        return true;
    }

    // The edge from corner `from` to the next, as the shader takes it: positive inside.
    void Edge(const Placed& placed, int from, float out[4]) {
        const float* a = placed.corners[from];
        const float* b = placed.corners[(from + 1) % 4];
        float nx = b[1] - a[1];
        float ny = a[0] - b[0];
        const float length = std::hypot(nx, ny);
        nx /= length > 0.0f ? length : 1.0f;
        ny /= length > 0.0f ? length : 1.0f;
        float middle[2] = {0.0f, 0.0f};
        for (const auto& corner : placed.corners) {
            middle[0] += corner[0] / 4.0f;
            middle[1] += corner[1] / 4.0f;
        }
        const float offset = -(nx * a[0] + ny * a[1]);
        const float sign = nx * middle[0] + ny * middle[1] + offset < 0.0f ? -1.0f : 1.0f;
        out[0] = sign * nx;
        out[1] = sign * ny;
        out[2] = sign * offset;
        out[3] = 0.0f;
    }
}

void AimingOverhaul::Holo::OnCameraPlaced(const float eye[3], const float forward[3]) {
    const Scopes::Scope* scope = Scopes::InHand();
    alignas(16) float m[16];
    if (scope == nullptr || !scope->holo || !Laser::Carried() || !Laser::PlacedFrame(m)) {
        g_windows.Clear();
        return;
    }
    float corners[4][3];
    Corners(scope->window, corners);
    Window window;
    std::copy(eye, eye + 3, window.eye);
    std::copy(forward, forward + 3, window.forward);
    for (int i = 0; i < 4; i++) {
        Transform(m, corners[i], window.corners[i]);
    }
    Inertia::SightTurned(window.turn[0], window.turn[1]);
    g_windows.Push(window);
}

void AimingOverhaul::Holo::OnComposite(IDirect3DDevice9* device, IDirect3DSurface9*) {
    const Scopes::Scope* scope = Scopes::InHand();
    if (scope == nullptr || !scope->holo) {
        return;
    }
    // Off the camera from the gun as drawn, or failing that, in the world as the game thread found it.
    Frame::Camera camera = Frame::WorldCamera();
    Window window = {};
    const bool found = g_windows.Nearest(camera, window);
    GunPose::Pose pose;
    if (GunPose::Drawn(pose)) {
        float corners[4][3];
        Corners(scope->window, corners);
        for (int i = 0; i < 4; i++) {
            GunPose::ToWorld(pose, corners[i], window.corners[i]);
        }
        std::fill(camera.position, camera.position + 3, 0.0f);
    } else if (!found) {
        return;
    }
    Placed placed;
    if (!Place(camera, window, placed)) {
        return;
    }
    IDirect3DPixelShader9* shader = g_shader.Get(device);
    IDirect3DTexture9* reticle = shader != nullptr ? Eyepiece::ReticleFor(device, *scope) : nullptr;
    if (reticle == nullptr) {
        return;
    }
    const float lit = scope->lit ? 1.0f : 0.0f;
    float constants[20] = {lit * Eyepiece::kHalo, lit * Eyepiece::kHeat, 0.0f, 0.0f};
    for (int i = 0; i < 4; i++) {
        Edge(placed, i, constants + 4 + i * 4);
    }

    ScreenDraw draw(device, 0, 5);
    draw.Premultiplied();
    draw.Linear(0);
    device->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);
    device->SetPixelShaderConstantF(0, constants, 5);
    device->SetTexture(0, reticle);
    device->SetPixelShader(shader);

    // The image's corners, its centre on the reticle's; each corner also carries its own pixel for
    // the shader to keep within the window.
    constexpr float kCorners[6][2] = {{-1, 1}, {1, 1}, {1, -1}, {1, -1}, {-1, -1}, {-1, 1}};
    ScreenDraw::Vertex vertices[6];
    for (size_t i = 0; i < 6; i++) {
        const float x = placed.centre[0] + kCorners[i][0] * placed.half;
        const float y = placed.centre[1] - kCorners[i][1] * placed.half;
        vertices[i] = {x, y, (kCorners[i][0] + 1.0f) / 2.0f, (1.0f - kCorners[i][1]) / 2.0f, x, y};
    }
    draw.Triangles(vertices, 6);
}

void AimingOverhaul::Holo::ReleaseDeviceObjects() {
    g_shader.Release();
}
