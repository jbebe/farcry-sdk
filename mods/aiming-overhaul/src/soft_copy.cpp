// A picture shrunk and blurred. See soft_copy.h.
#include "soft_copy.h"

#include "blur.h"
#include "engine/screen_draw.h"
#include "fcse_api.h"

#include "blur_blur_ps.h"
#include "soft_mask_ps.h"

#include <algorithm>

AimingOverhaul::SoftCopy::SoftCopy(const char* name)
    : m_name(name), m_blur(name, g_blurPixelShader), m_mask(name, g_softMaskPixelShader) {}

bool AimingOverhaul::SoftCopy::Ensure(IDirect3DDevice9* device, IDirect3DSurface9* source) {
    D3DSURFACE_DESC desc = {};
    source->GetDesc(&desc);
    const UINT width = (std::max)(desc.Width / 2, 1u);
    const UINT height = (std::max)(desc.Height / 2, 1u);
    if (m_owner == device && m_soft.texture != nullptr && m_width == width && m_height == height &&
        m_format == desc.Format) {
        return true;
    }
    AimingOverhaul::Release(m_soft);
    AimingOverhaul::Release(m_across);
    AimingOverhaul::Release(m_masked);
    if (m_refused) {
        return false;
    }
    m_owner = device;
    m_width = width;
    m_height = height;
    m_format = desc.Format;
    if (FAILED(CreateTarget(device, width, height, desc.Format, m_soft)) ||
        FAILED(CreateTarget(device, width, height, desc.Format, m_across)) ||
        FAILED(CreateTarget(device, width, height, desc.Format, m_masked))) {
        AimingOverhaul::Release(m_soft);
        AimingOverhaul::Release(m_across);
        AimingOverhaul::Release(m_masked);
        m_refused = true;
        FCSE::Logf("%s: the device refused the targets to blur in", m_name);
        return false;
    }
    return true;
}

bool AimingOverhaul::SoftCopy::Shrink(IDirect3DDevice9* device, IDirect3DSurface9* source) {
    if (!Ensure(device, source)) {
        return false;
    }
    // A target of our own cannot share the scene's multisampled depth.
    device->SetDepthStencilSurface(nullptr);
    device->StretchRect(source, nullptr, m_soft.surface, nullptr, D3DTEXF_LINEAR);
    return true;
}

IDirect3DTexture9* AimingOverhaul::SoftCopy::Soften(IDirect3DDevice9* device,
                                                    IDirect3DSurface9* source, float sigma) {
    IDirect3DPixelShader9* blur = m_blur.Get(device);
    if (blur == nullptr) {
        return nullptr;
    }
    ScreenDraw draw(device, Blur::kStep, 1);
    if (!Shrink(device, source)) {
        return nullptr;
    }
    const float width = static_cast<float>(m_width);
    const float height = static_cast<float>(m_height);
    const float down = sigma / Blur::kSigmaSteps;
    const float across[4] = {down * height / width, 0.0f, 0.0f, 0.0f};
    const float downward[4] = {0.0f, down, 0.0f, 0.0f};
    draw.Linear(0);
    device->SetPixelShader(blur);
    draw.Separable(Blur::kStep, across, downward, m_soft.texture, m_across, m_soft.surface, width,
                   height);
    return m_soft.texture;
}

IDirect3DTexture9* AimingOverhaul::SoftCopy::SoftenAround(IDirect3DDevice9* device,
                                                          IDirect3DSurface9* source, float sigma,
                                                          IDirect3DTexture9* gunDepth) {
    IDirect3DPixelShader9* blur = m_blur.Get(device);
    IDirect3DPixelShader9* mask = m_mask.Get(device);
    if (blur == nullptr || mask == nullptr || gunDepth == nullptr) {
        return nullptr;
    }
    ScreenDraw draw(device, 0, Blur::kStep + 1);
    if (!Shrink(device, source)) {
        return nullptr;
    }
    const float width = static_cast<float>(m_width);
    const float height = static_cast<float>(m_height);
    draw.Linear(0);
    // The colour with the gun taken out, premultiplied by how much of it is not there.
    const float texel[4] = {1.0f / width, 1.0f / height, 0.0f, 0.0f};
    device->SetPixelShaderConstantF(0, texel, 1);
    device->SetRenderTarget(0, m_across.surface);
    device->SetTexture(0, m_soft.texture);
    device->SetTexture(1, gunDepth);
    device->SetPixelShader(mask);
    draw.Quad(0.0f, 0.0f, width, height);
    // Blurred, left as the colour times how much of it was there, for the picture's shader to divide.
    const float down = sigma / Blur::kSigmaSteps;
    const float across[4] = {down * height / width, 0.0f, 0.0f, 0.0f};
    const float downward[4] = {0.0f, down, 0.0f, 0.0f};
    device->SetPixelShader(blur);
    draw.Separable(Blur::kStep, across, downward, m_across.texture, m_soft, m_masked.surface, width,
                   height);
    return m_masked.texture;
}

void AimingOverhaul::SoftCopy::Release() {
    AimingOverhaul::Release(m_soft);
    AimingOverhaul::Release(m_across);
    AimingOverhaul::Release(m_masked);
    m_mask.Release();
    m_blur.Release();
    m_owner = nullptr;
    m_refused = false;
}
