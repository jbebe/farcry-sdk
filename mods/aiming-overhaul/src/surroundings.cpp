// The second view is shrunk to half its size and blurred across and down, as the other eye sees
// past the scope, before it is laid over the screen; the gun and the lens are drawn over it after.
// The zoomed world is drawn only where the lens takes its picture from: everywhere else the gun's
// depth pass leaves depth just behind the gun, nearer than the world.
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

#include <algorithm>
#include <cmath>
#include <numbers>
#include <optional>

namespace {
    // How soft the surroundings are, the blur's sigma as a share of the screen's height.
    constexpr float kSoftness = 0.007f;
    // Seconds the view takes to soften as a scope comes up to the eye, slower than the scope comes, and
    // to clear as it goes down.
    constexpr float kSoftening = 1.5f;
    constexpr float kClearing = 0.3f;
    // How soft the view is by the time the scope is wholly raised, whatever the time taken.
    constexpr float kRaiseSoftness = 0.7f;
    // A field of view narrower than the aim's by this share is a scope's.
    constexpr float kZoomed = 1.05f;

    AimingOverhaul::PixelShader g_shader{"surroundings", g_surroundingsPixelShader};
    AimingOverhaul::SoftCopy g_soft{"surroundings"};

    // The world's hole in the depth: its sides, how much wider it is than the lens, as the glass
    // fringes, in a share and in pixels, and the depth around it, which the gun's squeezed depth
    // range stays nearer than; a free scope's hole is wider still.
    constexpr int kHoleSides = 96;
    constexpr float kHoleWider = 1.1f;
    constexpr float kFreeHoleWider = 1.6f;
    constexpr float kHoleMargin = 4.0f;
    constexpr float kHiddenDepth = 0.5f;

    // The frame the world outside the lens was hidden in, which the surroundings then cover.
    uint32_t g_hiddenFrame = AimingOverhaul::Frame::kNever;

    // On the render thread, how soft the view is, nought to one, and when that was last worked out.
    float g_softness = 0.0f;
    double g_softenedAt = 0.0;

    // The shader, where the surroundings are laid down this frame: with the second view drawn.
    IDirect3DPixelShader9* Shader(IDirect3DDevice9* device) {
        return AimingOverhaul::SecondView::Latest() != nullptr ? g_shader.Get(device) : nullptr;
    }

    // The second view, shrunk and blurred across and down; null if it could not be.
    IDirect3DTexture9* Soften(IDirect3DDevice9* device, IDirect3DTexture9* view) {
        IDirect3DSurface9* source = nullptr;
        view->GetSurfaceLevel(0, &source);
        IDirect3DTexture9* soft = g_soft.Soften(device, source, kSoftness);
        AimingOverhaul::Release(source);
        return soft;
    }

    // Depth over the screen, all but a hole around where the lens takes its picture from.
    void HideOutside(IDirect3DDevice9* device, const AimingOverhaul::Eyepiece::Opening& lens) {
        const float width = static_cast<float>(AimingOverhaul::Frame::Width());
        const float height = static_cast<float>(AimingOverhaul::Frame::Height());
        const float centreX = width / 2.0f + lens.pictureX * height;
        const float centreY = height / 2.0f + lens.pictureY * height;
        // The polygon's sides lie outside the circle they are drawn around.
        const float step = 2.0f * std::numbers::pi_v<float> / kHoleSides;
        const float wider = lens.free ? kFreeHoleWider : kHoleWider;
        const float inner = (lens.radius * wider * height + kHoleMargin) / std::cos(step / 2.0f);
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
        draw.DepthOnly(kHiddenDepth);
        draw.Triangles(ring, kHoleSides * 6);
    }
}

void AimingOverhaul::Surroundings::OnGunDepth(IDirect3DDevice9* device) {
    const uint32_t frame = Frame::Number();
    if (g_hiddenFrame == frame || Shader(device) == nullptr) {
        return;
    }
    if (const std::optional<Eyepiece::Opening> lens = Eyepiece::LastOpen()) {
        g_hiddenFrame = frame;
        HideOutside(device, *lens);
    }
}

float AimingOverhaul::Surroundings::Want(float cameraFov) {
    // The renderer's field of view is the angle across the screen. The frame asked for decides, not
    // the game's state, which can be a frame or two ahead of it.
    const float aspect = static_cast<float>(Frame::Width()) / static_cast<float>(Frame::Height());
    const float aimed = 2.0f * std::atan(aspect / Aim::AimScaleY());
    return Eyepiece::LensCarried() && cameraFov * kZoomed < aimed ? aimed : 0.0f;
}

void AimingOverhaul::Surroundings::BeforeColour(IDirect3DDevice9* device) {
    // The lens draws its own picture over what is here from a copy taken before, so the whole screen
    // is covered; what the depth pass hid is covered even where the lens did not open this frame.
    const bool covered = Eyepiece::Opened() || g_hiddenFrame == Frame::Number();
    const double now = Now();
    const float seconds = static_cast<float>(std::clamp(now - g_softenedAt, 0.0, 0.1));
    g_softenedAt = now;
    const bool raised = covered || (Eyepiece::LensCarried() && Aim::Aiming());
    g_softness = Approach(g_softness, raised ? 1.0f : 0.0f, seconds / (raised ? kSoftening : kClearing));
    // As soft as the raise has come at least, so the half-size view the lens opens on is not told from
    // the view before it.
    if (Eyepiece::LensCarried()) {
        g_softness = (std::max)(g_softness, kRaiseSoftness * Aim::Raised());
    }
    const float width = static_cast<float>(Frame::Width());
    const float height = static_cast<float>(Frame::Height());

    IDirect3DTexture9* view = nullptr;
    IDirect3DTexture9* soft = nullptr;
    float soften[4] = {Ease(g_softness), 1.0f, 0.0f, 0.0f};
    IDirect3DPixelShader9* shader = nullptr;
    if (covered) {
        // Left sharp where it cannot be softened.
        shader = Shader(device);
        view = SecondView::Latest();
        soft = shader != nullptr ? Soften(device, view) : nullptr;
    } else if (g_softness > 0.0f && (shader = g_shader.Get(device)) != nullptr) {
        // The scope coming up or going down: the unzoomed world as drawn, softened by as much.
        IDirect3DSurface9* target = nullptr;
        if (SUCCEEDED(device->GetRenderTarget(0, &target))) {
            soft = g_soft.Soften(device, target, kSoftness);
            AimingOverhaul::Release(target);
        }
        view = soft;
        soften[0] = 1.0f;
        soften[1] = Ease(g_softness);
    }
    if (shader == nullptr || view == nullptr) {
        return;
    }

    ScreenDraw draw(device, 0, 2);
    device->SetPixelShaderConstantF(1, soften, 1);
    device->SetTexture(0, soft != nullptr ? soft : view);
    device->SetTexture(1, view);
    draw.Linear(0);
    draw.Linear(1);
    draw.KeepAlpha();
    device->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    device->SetPixelShader(shader);
    draw.Quad(0.0f, 0.0f, width, height);
}

void AimingOverhaul::Surroundings::ReleaseDeviceObjects() {
    g_shader.Release();
    g_soft.Release();
}
