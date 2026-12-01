// The second view is shrunk to half its size and blurred across and down, as the other eye sees
// past the scope, before it is laid down outside the eyepiece, where the scope's own view is hidden
// from the world's passes by depth, as the engine's scope tube hides what is behind it.
#include "surroundings.h"

#include "ease.h"
#include "engine/aim.h"
#include "engine/frame.h"
#include "engine/screen_draw.h"
#include "engine/second_view.h"
#include "engine/shader.h"
#include "eyepiece.h"
#include "soft_copy.h"

#include "surroundings_ps.h"

#include <atomic>
#include <cmath>
#include <numbers>
#include <optional>

namespace {
    // How soft the surroundings are, the blur's sigma as a share of the screen's height.
    constexpr float kSoftness = 0.007f;
    // Seconds the surroundings take to soften once the eyepiece opens, and the seconds it has to
    // be gone for to open anew.
    constexpr float kSoftening = 0.25f;
    constexpr double kGone = 0.1;

    AimingOverhaul::PixelShader g_shader{"surroundings", g_surroundingsPixelShader};
    AimingOverhaul::SoftCopy g_soft{"surroundings"};

    // The hole left in the depth: its sides, and how far it reaches past the opening, in pixels.
    constexpr int kHoleSides = 96;
    constexpr float kHoleMargin = 2.0f;

    std::atomic<bool> g_enabled{true};
    // The frame the world outside the opening was hidden in, which the surroundings then cover.
    uint32_t g_hiddenFrame = AimingOverhaul::Frame::kNever;
    // The camera's field of view the last time the player was not aiming, in radians.
    float g_ownFov = 0.0f;
    // On the render thread, when the eyepiece opened and when it was last seen open.
    double g_openedAt = 0.0;
    double g_seenOpen = -1e9;

    // The shader, where the surroundings are laid down this frame: switched on or `covering` what
    // was hidden for them, with the second view drawn.
    IDirect3DPixelShader9* Shader(IDirect3DDevice9* device, bool covering) {
        return (g_enabled || covering) && AimingOverhaul::SecondView::Latest() != nullptr
                   ? g_shader.Get(device)
                   : nullptr;
    }

    // The second view, shrunk and blurred across and down; null if it could not be.
    IDirect3DTexture9* Soften(IDirect3DDevice9* device, IDirect3DTexture9* view) {
        IDirect3DSurface9* source = nullptr;
        view->GetSurfaceLevel(0, &source);
        IDirect3DTexture9* soft = g_soft.Soften(device, source, kSoftness);
        AimingOverhaul::Release(source);
        return soft;
    }

    // Depth nearer than anything of the world's over the screen, all but a hole around the opening.
    void HideOutside(IDirect3DDevice9* device, const AimingOverhaul::Eyepiece::Opening& opening) {
        const float width = static_cast<float>(AimingOverhaul::Frame::Width());
        const float height = static_cast<float>(AimingOverhaul::Frame::Height());
        const float centreX = width / 2.0f + opening.x * height;
        const float centreY = height / 2.0f + opening.y * height;
        // The polygon's sides lie outside the circle they are drawn around.
        const float step = 2.0f * std::numbers::pi_v<float> / kHoleSides;
        const float inner = (opening.radius * height + kHoleMargin) / std::cos(step / 2.0f);
        const float outer = 2.0f * (width + height);
        AimingOverhaul::ScreenDraw::Vertex in[kHoleSides + 1];
        AimingOverhaul::ScreenDraw::Vertex out[kHoleSides + 1];
        for (int corner = 0; corner <= kHoleSides; corner++) {
            const float x = std::cos(step * static_cast<float>(corner));
            const float y = std::sin(step * static_cast<float>(corner));
            in[corner] = {centreX + inner * x, centreY + inner * y};
            out[corner] = {centreX + outer * x, centreY + outer * y};
        }
        AimingOverhaul::ScreenDraw::Vertex ring[kHoleSides * 6];
        for (int side = 0; side < kHoleSides; side++) {
            AimingOverhaul::ScreenDraw::Vertex* quad = ring + side * 6;
            quad[0] = in[side];
            quad[1] = out[side];
            quad[2] = out[side + 1];
            quad[3] = in[side];
            quad[4] = out[side + 1];
            quad[5] = in[side + 1];
        }
        AimingOverhaul::ScreenDraw draw(device, 0, 0);
        draw.DepthOnly();
        draw.Triangles(ring, kHoleSides * 6);
    }
}

void AimingOverhaul::Surroundings::OnGunDepth(IDirect3DDevice9* device) {
    const uint32_t frame = Frame::Number();
    if (g_hiddenFrame == frame || Shader(device, false) == nullptr) {
        return;
    }
    if (const std::optional<Eyepiece::Opening> opening = Eyepiece::Open()) {
        g_hiddenFrame = frame;
        HideOutside(device, *opening);
    }
}

float AimingOverhaul::Surroundings::Want(float cameraFov) {
    if (!Aim::Aiming()) {
        g_ownFov = cameraFov;
    }
    return g_enabled && Eyepiece::Expected() ? g_ownFov : 0.0f;
}

void AimingOverhaul::Surroundings::BeforeColour(IDirect3DDevice9* device) {
    IDirect3DTexture9* view = SecondView::Latest();
    const std::optional<Eyepiece::Opening> opening = Eyepiece::Open();
    const double now = Now();
    if (opening) {
        if (now - g_seenOpen > kGone) {
            g_openedAt = now;
        }
        g_seenOpen = now;
    }
    // What the depth pass hid this frame is covered even if the switch has gone off since.
    IDirect3DPixelShader9* shader =
        opening ? Shader(device, g_hiddenFrame == Frame::Number()) : nullptr;
    if (shader == nullptr) {
        return;
    }
    // Left sharp where it cannot be softened, so that nothing hidden shows.
    IDirect3DTexture9* soft = Soften(device, view);
    const float width = static_cast<float>(Frame::Width());
    const float height = static_cast<float>(Frame::Height());
    const float constants[8] = {
        width / height, opening->x, opening->y, opening->radius,
        Through(now - g_openedAt, kSoftening), 0.0f, 0.0f, 0.0f,
    };

    ScreenDraw draw(device, 0, 2);
    device->SetPixelShaderConstantF(0, constants, 2);
    device->SetTexture(0, soft != nullptr ? soft : view);
    device->SetTexture(1, view);
    draw.Linear(0);
    draw.Linear(1);
    draw.KeepAlpha();
    device->SetPixelShader(shader);
    draw.Quad(0.0f, 0.0f, width, height);
}

void AimingOverhaul::Surroundings::SetEnabled(bool enabled) {
    g_enabled = enabled;
}

void AimingOverhaul::Surroundings::ReleaseDeviceObjects() {
    g_shader.Release();
    g_soft.Release();
}
