#include "haze.h"

#include "angles.h"
#include "depth_constants.h"
#include "sky_model.h"

#include "engine/blur_targets.h"
#include "engine/camera.h"
#include "engine/clock.h"
#include "engine/cloud_layer.h"
#include "engine/depth_texture.h"
#include "engine/dome_draw.h"
#include "engine/frame_copy.h"
#include "engine/noise.h"
#include "engine/screen_draw.h"
#include "engine/shader.h"
#include "engine/solid_depth.h"
#include "tuning.h"
#include "weather/weather.h"

#include "haze_blur_ps.h"
#include "haze_mask_ps.h"
#include "haze_ps.h"

#include <algorithm>
#include <cmath>

namespace {
    constexpr UINT kFirstConstant = SkyOverhaul::DepthConstants::kFirst;
    constexpr UINT kOwnConstant = kFirstConstant + SkyOverhaul::DepthConstants::kCount;
    constexpr UINT kOwnConstants = 5;
    // Set per pass of the mask's blur, after the frame's.
    constexpr UINT kAxisConstant = kOwnConstant + kOwnConstants;

    constexpr DWORD kSolidDepthSampler = 1;
    constexpr DWORD kMaskSampler = 2;
    constexpr DWORD kTurbulenceSampler = 4;

    // The sun's height, as a sine, over which the ground heats up: about 15 to 45 degrees.
    constexpr float kHeatLow = 0.26f;
    constexpr float kHeatHigh = 0.7f;

    // How far the air bends a look at full strength over 200 m of hot air, in radians: about two
    // pixels at 1080 lines.
    constexpr float kFullBend = 0.002f;

    // A standing eye's height over the ground, in metres: the height the air's heat is reckoned
    // from, and what turns a mirage's start distance into the steepest look that shows one.
    constexpr float kStandingEye = 1.8f;

    // How far off the waves are the size the wave sliders give, in metres.
    constexpr float kWaveReference = 100.0f;

    // Kept short so the shimmer's coordinates stay precise; it jumps once when the clock wraps.
    constexpr float kClockWrap = 3600.0f;

    constexpr float kRadiansPerArcMinute = SkyOverhaul::Radians(1.0f) / 60.0f;

    // Below this none of it changes anything a player could see.
    constexpr float kFaintest = 0.002f;

    // The nearest sheet of hot air, in metres from the eye: shaders/haze.fx's SHEET_DISTANCES[0].
    constexpr float kNearestSheet = 15.0f;

    bool g_enabled = false;
    SkyOverhaul::PixelShader g_shader{"haze", g_hazePixelShader};
    SkyOverhaul::PixelShader g_maskShader{"haze mask", g_hazeMaskPixelShader};
    SkyOverhaul::PixelShader g_blurShader{"haze blur", g_hazeBlurPixelShader};
    // Where a mirage shows, at half resolution, and the other half of its blur.
    SkyOverhaul::BlurTargets g_mask{"haze mask"};
    SkyOverhaul::Stopwatch g_stopwatch;
    float g_seconds = 0.0f;
    // The widest view seen, as one over the tangent of half its height: the unzoomed one.
    float g_widest = 0.0f;

    // Where a mirage shows, into the mask, blurred.
    void DrawMask(const SkyOverhaul::Frame::Pass& pass, SkyOverhaul::DrawGuard& draw,
                  IDirect3DPixelShader9* maskShader, IDirect3DPixelShader9* blurShader) {
        SkyOverhaul::AwayFromPass away(pass);
        pass.device->SetRenderTarget(0, g_mask.First().surface);
        pass.device->SetPixelShader(maskShader);
        draw.ClipQuad(0.0f);
        pass.device->SetPixelShader(blurShader);
        g_mask.Blur(pass.device, draw, kAxisConstant);
    }
}

void SkyOverhaul::Haze::OnScenePass(const Frame::Pass& pass) {
    if (!g_enabled || !pass.sky || !pass.live) {
        return;
    }
    const Tuning::Values v = Tuning::Current();
    // The shimmer's own clock, so its speed can change without the waves jumping.
    g_seconds = std::fmod(g_seconds + g_stopwatch.Lap() * v.hazeWaveSpeed, kClockWrap);

    CloudLayer::Lighting lighting;
    DepthTexture::Found depth = {};
    Camera::View view;
    if (!CloudLayer::Latest(lighting) || !DepthTexture::Latest(depth) ||
        !Camera::Read(pass.device, view) || view.horizontalScale == 0.0f ||
        view.verticalScale == 0.0f) {
        return;
    }

    // Stateless: the ground is as hot as the sun is high, and cloud and rain cool it.
    const float heat =
        std::clamp((lighting.sunDirection[2] - kHeatLow) / (kHeatHigh - kHeatLow), 0.0f, 1.0f) *
        Weather::AirNow(lighting.storm).heat;
    // The mirage tells bare ground from grass by the depth without it, wanted only while one shows.
    SolidDepth::SetWanted(SolidDepth::User::Haze, heat * v.mirageStrength >= kFaintest);
    SolidDepth::Found solid = {};
    const float mirage = SolidDepth::Latest(solid) ? heat * v.mirageStrength : 0.0f;
    if ((std::max)(heat * v.hazeStrength, mirage) < kFaintest) {
        return;
    }
    IDirect3DDevice9* device = pass.device;
    IDirect3DPixelShader9* shader = g_shader.Get(device);
    IDirect3DTexture9* world =
        shader != nullptr && Noise::Ensure(device) ? FrameCopy::Take(pass) : nullptr;
    if (world == nullptr) {
        return;
    }

    const UINT halfWidth = (pass.backBuffer.Width + 1) / 2;
    const UINT halfHeight = (pass.backBuffer.Height + 1) / 2;
    IDirect3DPixelShader9* maskShader = g_maskShader.Get(device);
    IDirect3DPixelShader9* blurShader = g_blurShader.Get(device);
    const bool masked = mirage >= kFaintest && maskShader != nullptr && blurShader != nullptr &&
                        g_mask.Ensure(device, halfWidth, halfHeight);

    ScreenDraw draw(device, kFirstConstant, kAxisConstant + 1 - kFirstConstant);
    DepthConstants::Set(device, view, depth, pass.backBuffer.Width, pass.backBuffer.Height);
    float projection[2];
    SolidDepth::Projection(view, projection);
    const float slope = Radians(v.mirageSlope);
    // A scope magnifies the air's bend less than the world, so the heat stays shimmer.
    g_widest = g_widest > 0.0f ? (std::min)(g_widest, view.verticalScale) : view.verticalScale;
    const float zoom = view.verticalScale / g_widest;
    const float constants[kOwnConstants * 4] = {
        heat * v.hazeStrength * kFullBend / std::sqrt(zoom), masked ? mirage : 0.0f,
        kStandingEye / v.mirageDistance, v.hazeHeight,
        g_seconds, zoom, v.hazeWaveWidth * kRadiansPerArcMinute * kWaveReference,
        v.hazeWaveHeight * kRadiansPerArcMinute * kWaveReference,
        projection[0], projection[1], 1.0f / static_cast<float>(halfWidth),
        1.0f / static_cast<float>(halfHeight),
        std::cos(slope), std::cos(0.5f * slope), v.mirageDistance, 2.0f * v.mirageDistance,
        v.hazeFarStart, (std::max)(v.hazeFarEnd, v.hazeFarStart + 1.0f), v.hazeFarWobble,
        kStandingEye};
    device->SetPixelShaderConstantF(kOwnConstant, constants, kOwnConstants);
    device->SetTexture(kSolidDepthSampler, solid.texture);
    if (masked) {
        DrawMask(pass, draw, maskShader, blurShader);
    }

    draw.KeepAlpha();
    device->SetPixelShader(shader);
    device->SetTexture(0, world);
    device->SetTexture(kMaskSampler, masked ? g_mask.First().texture : nullptr);
    device->SetTexture(kTurbulenceSampler, Noise::Turbulence());
    // The bend moves a look by fractions of a pixel, the mask is half the size, and the turbulence
    // is a few texels a cell.
    for (DWORD sampler : {DWORD{0}, kMaskSampler, kTurbulenceSampler}) {
        draw.Linear(sampler);
    }
    draw.Wrap(kTurbulenceSampler);
    // How much longer a look to the view's corner is than one straight ahead.
    const float corner = std::sqrt(1.0f + 1.0f / (view.horizontalScale * view.horizontalScale) +
                                   1.0f / (view.verticalScale * view.verticalScale));
    // Passes only where the world lies past the first sheet and the mirage's start, nearer than
    // which the shader gives the picture back as it is.
    device->SetRenderState(D3DRS_ZENABLE, D3DZB_TRUE);
    draw.ClipQuad(
        Camera::BufferDepth(view, (std::min)(kNearestSheet, v.mirageDistance) / corner));
}

void SkyOverhaul::Haze::ReleaseDeviceObjects() {
    g_mask.Release();
    g_shader.Release();
    g_maskShader.Release();
    g_blurShader.Release();
}

void SkyOverhaul::Haze::SetEnabled(bool enabled) {
    g_enabled = enabled;
    SolidDepth::SetWanted(SolidDepth::User::Haze, false);
    DomeDraw::SetWatchDepth(DomeDraw::DepthUser::Haze, enabled);
}
