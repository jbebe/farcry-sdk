// The second view is shrunk to half its size and blurred across and down, as the other eye sees
// past the scope, before it is laid over the screen; the gun and the lens are drawn over it after.
// The zoomed world is drawn only where the lens takes its picture from: everywhere else the gun's
// depth pass leaves depth just behind the gun, nearer than the world.
#include "surroundings.h"

#include "ease.h"
#include "engine/aim.h"
#include "engine/frame.h"
#include "engine/plain_copy.h"
#include "engine/screen_draw.h"
#include "engine/second_view.h"
#include "engine/weapon_draws.h"
#include "engine/shader.h"
#include "eyepiece.h"
#include "soft_copy.h"
#include "tuning.h"

#include "soft_alpha_ps.h"
#include "surroundings_ps.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <numbers>
#include <optional>

namespace {
    // Seconds the view takes to clear as a scope goes down, and the screen as it was just before the
    // zoomed view to fade into it.
    constexpr float kClearing = 0.3f;
    constexpr float kCrossfade = 0.3f;
    // How far raised the gun is from the frame the zoomed view fades out of is taken.
    constexpr float kHeldFrom = 0.95f;
    // A field of view narrower than the aim's by this share is a scope's.
    constexpr float kZoomed = 1.05f;

    AimingOverhaul::PixelShader g_shader{"surroundings", g_surroundingsPixelShader};
    AimingOverhaul::PixelShader g_alpha{"surroundings alpha", g_softAlphaPixelShader};
    AimingOverhaul::SoftCopy g_soft{"surroundings"};
    // The screen as the last frame of the raise showed it, whether it is held, and seconds into its
    // fade.
    AimingOverhaul::PlainCopy g_held{"surroundings held"};
    bool g_holding = false;
    // Whether the second view was drawn once since the last load, so the engine has made what it needs.
    std::atomic<bool> g_warmed{false};
    // Whether the held copy's alpha says where the gun was not.
    bool g_heldMasked = false;
    double g_faded = 0.0;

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

    // How soft the surroundings are, the blur's sigma as a share of the screen's height.
    float Softness() { return AimingOverhaul::Tuning::Sights().surroundingsBlur / 1080.0f; }

    // The second view, shrunk and blurred across and down; null if it could not be.
    IDirect3DTexture9* Soften(IDirect3DDevice9* device, IDirect3DTexture9* view) {
        IDirect3DSurface9* source = nullptr;
        view->GetSurfaceLevel(0, &source);
        IDirect3DTexture9* soft = g_soft.Soften(device, source, Softness());
        AimingOverhaul::Release(source);
        return soft;
    }

    // Lays `soft` over `sharp`, `soften` x of the way, with alpha `soften` y, over the whole screen,
    // its colour times `brightness`.
    void Lay(IDirect3DDevice9* device, IDirect3DPixelShader9* shader, IDirect3DTexture9* soft,
             IDirect3DTexture9* sharp, const float soften[4], float brightness) {
        AimingOverhaul::ScreenDraw draw(device, 0, 2);
        const float gain[4] = {brightness, 0.0f, 0.0f, 0.0f};
        device->SetPixelShaderConstantF(1, soften, 1);
        device->SetPixelShaderConstantF(2, gain, 1);
        device->SetTexture(0, soft);
        device->SetTexture(1, sharp);
        draw.Linear(0);
        draw.Linear(1);
        draw.KeepAlpha();
        device->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
        device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
        device->SetPixelShader(shader);
        draw.Quad(0.0f, 0.0f, static_cast<float>(AimingOverhaul::Frame::Width()),
                  static_cast<float>(AimingOverhaul::Frame::Height()));
    }

    // Keeps the screen as it stands, for the zoomed view to fade out of, its alpha nought where the
    // gun's black unshaded area is.
    bool Hold(IDirect3DDevice9* device) {
        IDirect3DSurface9* target = nullptr;
        if (FAILED(device->GetRenderTarget(0, &target))) {
            return false;
        }
        // A frame without the gun's depth cannot say where its black area is, so it is not held.
        AimingOverhaul::WeaponDraws::Depth depth;
        IDirect3DPixelShader9* alpha = g_alpha.Get(device);
        IDirect3DTexture9* held = alpha != nullptr && AimingOverhaul::WeaponDraws::GunDepth(depth)
                                      ? g_held.Take(device, target)
                                      : nullptr;
        AimingOverhaul::Release(target);
        g_heldMasked = false;
        IDirect3DSurface9* surface = nullptr;
        if (held != nullptr && SUCCEEDED(held->GetSurfaceLevel(0, &surface))) {
            AimingOverhaul::ScreenDraw draw(device, 0, 1);
            D3DSURFACE_DESC desc = {};
            surface->GetDesc(&desc);
            const float texel[4] = {1.0f / static_cast<float>(depth.width), 1.0f / static_cast<float>(depth.height),
                                    0.0f, 0.0f};
            device->SetPixelShaderConstantF(0, texel, 1);
            device->SetRenderTarget(0, surface);
            device->SetTexture(1, depth.texture);
            device->SetRenderState(D3DRS_COLORWRITEENABLE, D3DCOLORWRITEENABLE_ALPHA);
            device->SetPixelShader(alpha);
            draw.Quad(0.0f, 0.0f, static_cast<float>(desc.Width), static_cast<float>(desc.Height));
            g_heldMasked = true;
        }
        AimingOverhaul::Release(surface);
        return held != nullptr;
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
    if (const std::optional<Eyepiece::Opening> lens = Eyepiece::Planned()) {
        g_hiddenFrame = frame;
        HideOutside(device, *lens);
    }
}

float AimingOverhaul::Surroundings::Want(float cameraFov) {
    // Before the screen's size is known there is no size to draw it at.
    if (Frame::Width() == 0) {
        return 0.0f;
    }
    // The renderer's field of view is the angle across the screen. The frame asked for decides, not
    // the game's state, which can be a frame or two ahead of it.
    // The first frame after a load draws it once as the view is, so no scope coming up makes it.
    if (!g_warmed) {
        g_warmed = true;
        return cameraFov;
    }
    if (!Eyepiece::LensCarried()) {
        return 0.0f;
    }
    const float aspect = static_cast<float>(Frame::Width()) / static_cast<float>(Frame::Height());
    const float aimed = 2.0f * std::atan(aspect / Aim::AimScaleY());
    return cameraFov * kZoomed < aimed ? aimed : 0.0f;
}

void AimingOverhaul::Surroundings::BeforeColour(IDirect3DDevice9* device) {
    // The lens draws its own picture over what is here from a copy taken before, so the whole screen
    // is covered; what the depth pass hid is covered even where the lens did not open this frame.
    const bool covered = Eyepiece::Opened() || g_hiddenFrame == Frame::Number();
    const bool zoomed = AimingOverhaul::WeaponDraws::ZoomedFrame();
    const double now = Now();
    const float seconds = static_cast<float>(std::clamp(now - g_softenedAt, 0.0, 0.1));
    g_softenedAt = now;
    const bool aiming = Eyepiece::LensCarried() && Aim::Aiming();
    const bool raised = covered || aiming;
    g_softness = Approach(g_softness, raised ? 1.0f : 0.0f,
                          seconds / (raised ? Tuning::Sights().scopeBlur : kClearing));

    IDirect3DTexture9* view = nullptr;
    IDirect3DTexture9* soft = nullptr;
    float soften[4] = {Ease(g_softness), 1.0f, 0.0f, 0.0f};
    IDirect3DPixelShader9* shader = nullptr;
    if (covered) {
        // Left sharp where it cannot be softened.
        shader = Shader(device);
        view = SecondView::Latest();
        soft = shader != nullptr ? Soften(device, view) : nullptr;
    } else if (!zoomed && g_softness > 0.0f && (shader = g_shader.Get(device)) != nullptr) {
        // The scope coming up or going down: the unzoomed world as drawn, softened by as much, from
        // where the gun's black unshaded area is not.
        IDirect3DSurface9* target = nullptr;
        if (SUCCEEDED(device->GetRenderTarget(0, &target))) {
            // Without the gun's depth to keep its black unshaded area out, nothing is laid.
            AimingOverhaul::WeaponDraws::Depth depth;
            if (AimingOverhaul::WeaponDraws::GunDepth(depth)) {
                soft = g_soft.SoftenAround(device, target, Softness(), depth.texture);
                soften[2] = 1.0f;
                soften[3] = 1.0f;
            }
            AimingOverhaul::Release(target);
        }
        view = soft;
        soften[0] = 1.0f;
        soften[1] = Ease(g_softness);
    }
    // The second view comes out brighter than the world as drawn.
    if (shader != nullptr && view != nullptr) {
        Lay(device, shader, soft != nullptr ? soft : view, view, soften,
            covered ? Tuning::Sights().surroundingsBrightness : 1.0f);
    }
    // The zoomed view takes over from the last frame of the raise by fading out of it, under the gun
    // and the lens, from a picture already copied.
    if (!covered) {
        // Only a true raise frame near its end is held: a zoomed one is black outside the lens.
        g_faded = 0.0;
        g_holding = aiming && !zoomed && Aim::Raised() >= kHeldFrom && Hold(device);
        return;
    }
    IDirect3DPixelShader9* fade = g_holding ? g_shader.Get(device) : nullptr;
    g_faded += seconds;
    const float left = 1.0f - Through(g_faded, kCrossfade);
    if (fade != nullptr && left > 0.0f) {
        const float held[4] = {0.0f, left, g_heldMasked ? 1.0f : 0.0f, 0.0f};
        Lay(device, fade, g_held.Texture(), g_held.Texture(), held, 1.0f);
    } else {
        g_holding = false;
    }
}

void AimingOverhaul::Surroundings::Rewarm() {
    g_warmed = false;
}

void AimingOverhaul::Surroundings::ReleaseDeviceObjects() {
    g_shader.Release();
    g_soft.Release();
    g_alpha.Release();
    g_held.Release();
    g_holding = false;
    g_warmed = false;
}
