#include "engine/world_draw.h"

#include "dunia/render.h"
#include "fcse_api.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <d3d9.h>

namespace {
    using DevTools::WorldDraw::Dot;
    using DevTools::WorldDraw::FillFn;
    using DevTools::WorldDraw::Frame;
    using DevTools::WorldDraw::Vertex;

    Dunia::CRenderDeviceD3D9::EndSceneFn g_originalEndScene = nullptr;

    // The sky pass is the only world pass whose depth range is squeezed against the far plane.
    constexpr float kSkyPassMinZ = 0.9f;

    // c4 to c11: world to clip, then the projection, which the engine binds for every world shader
    // one row per register; c45: where the camera is.
    constexpr UINT kTransformRegister = 4;
    constexpr UINT kTransformRows = 8;
    constexpr UINT kCameraRegister = 45;
    // The projection's vertical scale, one over the tangent of half the vertical field of view.
    constexpr size_t kVerticalScale = 16 + 5;

    // How wide a line is on screen.
    constexpr float kLinePixels = 3.0f;

    constexpr size_t kFillSlots = 4;
    // How many segments a dot's disc is made of.
    constexpr int kDotSegments = 12;
    constexpr float kTwoPi = 6.2831853f;

    std::array<std::atomic<FillFn>, kFillSlots> g_fills{};
    Frame g_frame;
    std::vector<Vertex> g_ribbons;
    std::vector<Vertex> g_discs;

    struct Surface {
        IDirect3DSurface9* surface = nullptr;

        ~Surface() {
            if (surface != nullptr) {
                surface->Release();
            }
        }
    };

    // Whether the pass renders the world: an offscreen target of the back buffer's size, with depth.
    bool IsWorld(IDirect3DDevice9* device) {
        Surface target;
        Surface backBuffer;
        Surface depth;
        if (FAILED(device->GetRenderTarget(0, &target.surface)) || target.surface == nullptr ||
            FAILED(device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &backBuffer.surface)) ||
            backBuffer.surface == nullptr || target.surface == backBuffer.surface ||
            FAILED(device->GetDepthStencilSurface(&depth.surface)) || depth.surface == nullptr) {
            return false;
        }
        D3DSURFACE_DESC targetDesc = {};
        D3DSURFACE_DESC backBufferDesc = {};
        target.surface->GetDesc(&targetDesc);
        backBuffer.surface->GetDesc(&backBufferDesc);
        return targetDesc.Width == backBufferDesc.Width && targetDesc.Height == backBufferDesc.Height;
    }

    // The two edges of a line at `at`, running along `along`, turned to face the camera and as far
    // apart as `metresPerPixel` makes kLinePixels at `at`'s distance.
    void Edges(const Vertex& at, const float along[3], const float camera[3], float metresPerPixel,
               Vertex& minus, Vertex& plus) {
        const float toCamera[3] = {camera[0] - at.x, camera[1] - at.y, camera[2] - at.z};
        const float side[3] = {along[1] * toCamera[2] - along[2] * toCamera[1],
                               along[2] * toCamera[0] - along[0] * toCamera[2],
                               along[0] * toCamera[1] - along[1] * toCamera[0]};
        const float length = std::sqrt(side[0] * side[0] + side[1] * side[1] + side[2] * side[2]);
        const float distance = std::sqrt(toCamera[0] * toCamera[0] + toCamera[1] * toCamera[1] +
                                         toCamera[2] * toCamera[2]);
        const float half = length > 0.0f ? kLinePixels * 0.5f * metresPerPixel * distance / length
                                         : 0.0f;
        minus = {at.x - side[0] * half, at.y - side[1] * half, at.z - side[2] * half, at.colour};
        plus = {at.x + side[0] * half, at.y + side[1] * half, at.z + side[2] * half, at.colour};
    }

    // Each line as two triangles facing the camera, kLinePixels wide on screen.
    void Ribbons(const std::vector<Vertex>& lines, const float camera[3], float metresPerPixel) {
        g_ribbons.clear();
        for (size_t i = 0; i + 1 < lines.size(); i += 2) {
            const Vertex& a = lines[i];
            const Vertex& b = lines[i + 1];
            const float along[3] = {b.x - a.x, b.y - a.y, b.z - a.z};
            Vertex a0, a1, b0, b1;
            Edges(a, along, camera, metresPerPixel, a0, a1);
            Edges(b, along, camera, metresPerPixel, b0, b1);
            g_ribbons.insert(g_ribbons.end(), {a0, a1, b1, a0, b1, b0});
        }
    }

    // Each dot as a disc of kDotSegments triangles facing the camera, as wide on screen as its pixels.
    // The centre is pulled toward the camera by one radius, so the half that would sink into the
    // surface the dot sits on stays in front of it.
    void Discs(const std::vector<Dot>& dots, const float camera[3], float metresPerPixel) {
        g_discs.clear();
        for (const Dot& dot : dots) {
            float toCamera[3] = {camera[0] - dot.x, camera[1] - dot.y, camera[2] - dot.z};
            const float distance = std::sqrt(toCamera[0] * toCamera[0] + toCamera[1] * toCamera[1] +
                                             toCamera[2] * toCamera[2]);
            if (distance <= 0.0f) {
                continue;
            }
            for (float& axis : toCamera) {
                axis /= distance;
            }
            // Two axes across the view: a level one, or x when the view is straight up or down, and
            // the one square to both.
            float right[3] = {toCamera[1], -toCamera[0], 0.0f};
            float rightLength = std::sqrt(right[0] * right[0] + right[1] * right[1]);
            if (rightLength <= 0.0f) {
                right[0] = 1.0f;
                right[1] = 0.0f;
                rightLength = 1.0f;
            }
            for (float& axis : right) {
                axis /= rightLength;
            }
            const float up[3] = {toCamera[1] * right[2] - toCamera[2] * right[1],
                                 toCamera[2] * right[0] - toCamera[0] * right[2],
                                 toCamera[0] * right[1] - toCamera[1] * right[0]};

            const float radius = dot.pixels * 0.5f * metresPerPixel * distance;
            const Vertex centre = {dot.x + toCamera[0] * radius, dot.y + toCamera[1] * radius,
                                   dot.z + toCamera[2] * radius, dot.colour};
            auto rim = [&](int segment) {
                const float angle = kTwoPi * static_cast<float>(segment) / kDotSegments;
                const float across = std::cos(angle) * radius;
                const float along = std::sin(angle) * radius;
                return Vertex{centre.x + right[0] * across + up[0] * along,
                              centre.y + right[1] * across + up[1] * along,
                              centre.z + right[2] * across + up[2] * along, dot.colour};
            };
            Vertex previous = rim(0);
            for (int segment = 1; segment <= kDotSegments; ++segment) {
                const Vertex next = rim(segment);
                g_discs.insert(g_discs.end(), {centre, previous, next});
                previous = next;
            }
        }
    }

    void Triangles(IDirect3DDevice9* device, const std::vector<Vertex>& vertices) {
        if (vertices.size() >= 3) {
            device->DrawPrimitiveUP(D3DPT_TRIANGLELIST, static_cast<UINT>(vertices.size() / 3),
                                    vertices.data(), sizeof(Vertex));
        }
    }

    void Draw(IDirect3DDevice9* device, const D3DVIEWPORT9& viewport) {
        g_frame.lines.clear();
        g_frame.triangles.clear();
        g_frame.dots.clear();
        for (const auto& slot : g_fills) {
            if (const auto fill = slot.load(std::memory_order_relaxed)) {
                fill(g_frame);
            }
        }
        if (g_frame.lines.empty() && g_frame.triangles.empty() && g_frame.dots.empty()) {
            return;
        }
        float rows[kTransformRows * 4];
        float camera[4];
        IDirect3DStateBlock9* saved = nullptr;
        if (FAILED(device->GetVertexShaderConstantF(kTransformRegister, rows, kTransformRows)) ||
            FAILED(device->GetVertexShaderConstantF(kCameraRegister, camera, 1)) ||
            rows[kVerticalScale] <= 0.0f || viewport.Height == 0 ||
            FAILED(device->CreateStateBlock(D3DSBT_ALL, &saved))) {
            return;
        }
        // The height of the view at one metre's distance, over its height in pixels.
        const float metresPerPixel = 2.0f / (rows[kVerticalScale] * viewport.Height);
        Ribbons(g_frame.lines, camera, metresPerPixel);
        Discs(g_frame.dots, camera, metresPerPixel);

        // Fixed function multiplies row vectors, so the engine's rows go in as columns.
        D3DMATRIX projection = {};
        for (int row = 0; row < 4; ++row) {
            for (int column = 0; column < 4; ++column) {
                projection.m[column][row] = rows[row * 4 + column];
            }
        }
        D3DMATRIX identity = {};
        identity._11 = identity._22 = identity._33 = identity._44 = 1.0f;
        device->SetTransform(D3DTS_WORLD, &identity);
        device->SetTransform(D3DTS_VIEW, &identity);
        device->SetTransform(D3DTS_PROJECTION, &projection);

        // The sky pass's depth range would push every shape against the far plane.
        D3DVIEWPORT9 full = viewport;
        full.MinZ = 0.0f;
        full.MaxZ = 1.0f;
        device->SetViewport(&full);

        device->SetVertexShader(nullptr);
        device->SetPixelShader(nullptr);
        device->SetTexture(0, nullptr);
        device->SetFVF(D3DFVF_XYZ | D3DFVF_DIFFUSE);
        device->SetRenderState(D3DRS_ZENABLE, D3DZB_TRUE);
        device->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
        device->SetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
        device->SetRenderState(D3DRS_LIGHTING, FALSE);
        device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        device->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
        device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
        device->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
        device->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
        device->SetRenderState(D3DRS_STENCILENABLE, FALSE);
        device->SetRenderState(D3DRS_FOGENABLE, FALSE);
        device->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
        device->SetRenderState(D3DRS_CLIPPING, TRUE);
        device->SetRenderState(D3DRS_COLORWRITEENABLE, 0xF);
        device->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
        device->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
        device->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
        device->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
        device->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);

        Triangles(device, g_frame.triangles);
        Triangles(device, g_ribbons);
        // Dots write depth, so the bullet hole and dust the game draws later at the point stay behind.
        device->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
        Triangles(device, g_discs);

        saved->Apply();
        saved->Release();
    }

    int32_t __fastcall EndSceneDetour(void* self, void* unused) {
        const bool anyFill = std::any_of(g_fills.begin(), g_fills.end(), [](const auto& slot) {
            return slot.load(std::memory_order_relaxed) != nullptr;
        });
        auto* device = static_cast<IDirect3DDevice9*>(Dunia::CRenderDeviceD3D9::Direct3DDevice(self));
        D3DVIEWPORT9 viewport = {};
        if (anyFill && SUCCEEDED(device->GetViewport(&viewport)) &&
            viewport.MinZ >= kSkyPassMinZ && IsWorld(device) &&
            device->TestCooperativeLevel() == D3D_OK) {
            Draw(device, viewport);
        }
        return g_originalEndScene(self, unused);
    }
}

namespace DevTools::WorldDraw {

void Install() {
    const FCSE_PluginAPI* api = FCSE::ApiPointer();
    if (!Dunia::CRenderDeviceD3D9::EndScene) {
        api->Log("world draw: the engine device's EndScene was not found in this build - nothing "
                 "can be drawn");
        return;
    }
    // A rejected hook is already logged by FCSE.
    api->Hook(reinterpret_cast<void*>(Dunia::CRenderDeviceD3D9::EndScene.address()),
              reinterpret_cast<void*>(&EndSceneDetour),
              reinterpret_cast<void**>(&g_originalEndScene));
}

void SetFill(FillFn fill, bool on) {
    for (auto& slot : g_fills) {
        FillFn held = fill;
        slot.compare_exchange_strong(held, nullptr);
    }
    if (!on) {
        return;
    }
    for (auto& slot : g_fills) {
        FillFn empty = nullptr;
        if (slot.compare_exchange_strong(empty, fill)) {
            return;
        }
    }
    FCSE::ApiPointer()->Log("world draw: all four fill slots are taken");
}

}
