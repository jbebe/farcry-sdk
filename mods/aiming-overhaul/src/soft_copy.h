// A picture shrunk to half its size and blurred across and down, in targets of its own.
#pragma once

#include "engine/render_target.h"
#include "engine/shader.h"

#include <d3d9.h>

namespace AimingOverhaul {

class SoftCopy {
public:
    // `name` is what the log calls it when the device refuses its targets.
    explicit SoftCopy(const char* name);

    // `source` at half its size, blurred with a sigma of `sigma` screen heights, or null where the
    // device will not; the device's state is left as it was.
    IDirect3DTexture9* Soften(IDirect3DDevice9* device, IDirect3DSurface9* source, float sigma);

    // The same without what `gunDepth`, a half-size depth texture, holds the gun in: the blur
    // averages only the rest, so the gun's black unshaded area spreads nowhere. The picture is the
    // colour times how much of the rest was near, which is its alpha; null where the device will not.
    IDirect3DTexture9* SoftenAround(IDirect3DDevice9* device, IDirect3DSurface9* source, float sigma,
                                    IDirect3DTexture9* gunDepth);

    void Release();

private:
    bool Ensure(IDirect3DDevice9* device, IDirect3DSurface9* source);
    // `source` at half its size in m_soft, with no depth surface bound; false where the device will not.
    bool Shrink(IDirect3DDevice9* device, IDirect3DSurface9* source);

    const char* m_name;
    PixelShader m_blur;
    PixelShader m_mask;
    // The targets, on the device that made them, refused until a reset if it would not.
    IDirect3DDevice9* m_owner = nullptr;
    Target m_soft;
    Target m_across;
    Target m_masked;
    UINT m_width = 0;
    UINT m_height = 0;
    D3DFORMAT m_format = D3DFMT_UNKNOWN;
    bool m_refused = false;
};

}
