// The scope's optics, laid over its ocular: the eye's pupil, off to a side or too far back, takes only
// what it shares with the scope's exit pupil, so the lens goes dark from the side the eye missed it
// on, or from its rim as the eye moves back. A scope still being raised shows only its dark tube.
#include "scope_shadow.h"

#include "engine/aim.h"
#include "engine/screen_draw.h"
#include "engine/shader.h"
#include "eyepiece.h"

#include "scope_shadow_ps.h"

#include <atomic>

namespace {
    // How dark the lens gets where no light reaches the eye, and how far past its rim the dark blurs,
    // in lens radii.
    constexpr float kDarkness = 0.95f;
    constexpr float kBlurredRim = 1.1f;
    // The eye's pupil's radius, and how far behind the exit pupil the eye rests, in metres: near
    // enough that the settled eye sees the whole picture, far enough that missing the pupil by a
    // few millimetres darkens one side first.
    constexpr float kEyePupil = 0.002f;
    constexpr float kRestDistance = 0.006f;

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
    const float constants[kConstantCount * 4] = {
        ocular->eyeRight, ocular->eyeUp, width / height, kRestDistance + ocular->eyeBehind,
        ocular->exitPupil, kEyePupil, kBlurredRim, kDarkness,
        ocular->x, ocular->y, ocular->radius, ocular->tanPerRadius,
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
