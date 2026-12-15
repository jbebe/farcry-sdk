// A clear disc a little wider than the lens, swung off its centre as the look turns and as the eye
// strays off the scope's exit pupil, leaves the rest of the lens dark. It opens from nothing as the
// eye settles into the scope, so a scope still being raised shows only its dark tube.
#include "scope_shadow.h"

#include "engine/aim.h"
#include "engine/screen_draw.h"
#include "engine/shader.h"
#include "eyepiece.h"

#include "scope_shadow_ps.h"

#include <atomic>

namespace {
    // The shadow is the rim of the magnified tube, a circle wider than the lens by its soft edge, so
    // the edge just reaches the lens's while it is centred. In lens radii, then how dark it gets, and
    // how far past the lens's rim the dark blurs.
    constexpr float kSoftEdge = 0.45f;
    constexpr float kShadowRadius = 1.0f + kSoftEdge;
    constexpr float kDarkness = 0.95f;
    constexpr float kBlurredRim = 1.1f;

    constexpr UINT kConstantCount = 3;

    AimingOverhaul::PixelShader g_shadowShader{"scope shadow", g_scopeShadowPixelShader};

    std::atomic<bool> g_enabled{true};
}

void AimingOverhaul::ScopeShadow::OnGunPass(const Frame::Pass& pass) {
    const std::optional<Eyepiece::Opening> ocular = Eyepiece::Ocular();
    IDirect3DPixelShader9* shadow = g_enabled && ocular ? g_shadowShader.Get(pass.device) : nullptr;
    if (shadow == nullptr) {
        return;
    }

    const float width = static_cast<float>(Frame::Width());
    const float height = static_cast<float>(Frame::Height());
    const Aim::Swing swing = Aim::ScopeSwing();
    const float constants[kConstantCount * 4] = {
        swing.x + ocular->eyeOffX, swing.y + ocular->eyeOffY, width / height, 0.0f,
        kSoftEdge, kDarkness, kBlurredRim, kShadowRadius * Aim::Scoped(),
        ocular->x, ocular->y, ocular->radius, 0.0f,
    };

    IDirect3DDevice9* device = pass.device;
    ScreenDraw draw(device, 0, kConstantCount);
    device->SetPixelShaderConstantF(0, constants, kConstantCount);
    device->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ZERO);
    device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_SRCCOLOR);
    draw.KeepAlpha();
    device->SetPixelShader(shadow);
    draw.QuadAround(0.5f * width + ocular->x * height, 0.5f * height + ocular->y * height,
                    ocular->radius * kBlurredRim * height + 2.0f);
}

void AimingOverhaul::ScopeShadow::SetEnabled(bool enabled) {
    g_enabled = enabled;
}

void AimingOverhaul::ScopeShadow::ReleaseDeviceObjects() {
    g_shadowShader.Release();
}
