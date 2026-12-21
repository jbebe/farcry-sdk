#include "engine/world_draw.h"

#include "dunia/render.h"
#include "engine/renderer.h"
#include "fcse_api.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <d3d9.h>
#include <unordered_map>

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

    // How far from the hit toward the camera a dot's occlusion query is asked, in metres: what
    // stands nearer than this to the hit does not hide the dot.
    constexpr float kQueryLift = 0.1f;

    // A dot's occlusion query across frames. An answer comes a frame or two after the question; the
    // dot is drawn by the last one.
    struct Tracked {
        IDirect3DQuery9* query = nullptr;
        bool inFlight = false;
        bool answered = false;
        bool visible = false;
        uint32_t stamp = 0;
    };
    std::unordered_map<uint32_t, Tracked> g_tracked;
    uint32_t g_stamp = 0;
    bool g_queryFailed = false;
    // Whether this frame's dots were already handled by a world pass. The Present draw clears it:
    // the first qualifying pass after a Present is the main view's.
    bool g_dotsHandled = false;

    // A dot to draw over the finished frame: its centre in back-buffer pixels.
    struct Circle {
        float x;
        float y;
        float pixels;
        uint32_t colour;
    };
    std::vector<Circle> g_visible;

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

    // The camera-facing axes at a point seen along `toCamera`, a unit vector: a level one, or x when
    // the view is straight up or down, and the one square to both.
    void FaceCamera(const float toCamera[3], float right[3], float up[3]) {
        right[0] = toCamera[1];
        right[1] = -toCamera[0];
        right[2] = 0.0f;
        float length = std::sqrt(right[0] * right[0] + right[1] * right[1]);
        if (length <= 0.0f) {
            right[0] = 1.0f;
            right[1] = 0.0f;
            length = 1.0f;
        }
        for (int axis = 0; axis < 3; ++axis) {
            right[axis] /= length;
        }
        up[0] = toCamera[1] * right[2] - toCamera[2] * right[1];
        up[1] = toCamera[2] * right[0] - toCamera[0] * right[2];
        up[2] = toCamera[0] * right[1] - toCamera[1] * right[0];
    }

    // The two triangles a dot's occlusion query draws: a quad facing the camera, as wide on screen
    // as the dot, kQueryLift metres from the hit toward the camera, or halfway there when the
    // camera is nearer than twice that.
    bool QueryQuad(const Dot& dot, const float camera[3], float metresPerPixel, Vertex out[6]) {
        float toCamera[3] = {camera[0] - dot.x, camera[1] - dot.y, camera[2] - dot.z};
        const float distance = std::sqrt(toCamera[0] * toCamera[0] + toCamera[1] * toCamera[1] +
                                         toCamera[2] * toCamera[2]);
        if (distance <= 0.0f) {
            return false;
        }
        for (float& axis : toCamera) {
            axis /= distance;
        }
        float right[3];
        float up[3];
        FaceCamera(toCamera, right, up);
        const float lift = std::min(kQueryLift, distance * 0.5f);
        const float centre[3] = {dot.x + toCamera[0] * lift, dot.y + toCamera[1] * lift,
                                 dot.z + toCamera[2] * lift};
        const float half = dot.pixels * 0.5f * metresPerPixel * (distance - lift);
        auto corner = [&](float across, float along) {
            return Vertex{centre[0] + (right[0] * across + up[0] * along) * half,
                          centre[1] + (right[1] * across + up[1] * along) * half,
                          centre[2] + (right[2] * across + up[2] * along) * half, dot.colour};
        };
        const Vertex a = corner(-1, -1);
        const Vertex b = corner(1, -1);
        const Vertex c = corner(1, 1);
        const Vertex d = corner(-1, 1);
        const Vertex quad[6] = {a, b, c, a, c, d};
        std::copy(quad, quad + 6, out);
        return true;
    }

    // Where a world point lands in back-buffer pixels. The engine's registers hold the world-to-clip
    // matrix one row each, so a row dotted with the point is one clip coordinate. False behind the
    // camera.
    bool ToPixels(const float rows[], const D3DVIEWPORT9& viewport, const Dot& dot, float& x,
                  float& y) {
        float clip[4];
        for (int row = 0; row < 4; ++row) {
            clip[row] = rows[row * 4] * dot.x + rows[row * 4 + 1] * dot.y +
                        rows[row * 4 + 2] * dot.z + rows[row * 4 + 3];
        }
        if (clip[3] <= 0.0f) {
            return false;
        }
        x = static_cast<float>(viewport.X) + (clip[0] / clip[3] * 0.5f + 0.5f) * viewport.Width;
        y = static_cast<float>(viewport.Y) + (0.5f - clip[1] / clip[3] * 0.5f) * viewport.Height;
        return true;
    }

    void ReleaseQuery(Tracked& tracked) {
        if (tracked.query != nullptr) {
            tracked.query->Release();
            tracked.query = nullptr;
        }
    }

    void ForgetDots() {
        for (auto& entry : g_tracked) {
            ReleaseQuery(entry.second);
        }
        g_tracked.clear();
        g_visible.clear();
    }

    // Asks each dot's occlusion query, first reading the last one if it has answered, and publishes
    // the dots that were visible at their last answer.
    void QueryDots(IDirect3DDevice9* device, const D3DVIEWPORT9& viewport, const float rows[],
                   const float camera[3], float metresPerPixel) {
        g_visible.clear();
        ++g_stamp;
        for (const Dot& dot : g_frame.dots) {
            float x;
            float y;
            Vertex quad[6];
            if (!ToPixels(rows, viewport, dot, x, y) ||
                !QueryQuad(dot, camera, metresPerPixel, quad)) {
                continue;
            }
            Tracked& tracked = g_tracked[dot.id];
            tracked.stamp = g_stamp;
            if (tracked.inFlight) {
                DWORD passed = 0;
                const HRESULT result = tracked.query->GetData(&passed, sizeof(passed), 0);
                if (result == S_OK) {
                    tracked.inFlight = false;
                    tracked.answered = true;
                    tracked.visible = passed > 0;
                } else if (result != S_FALSE) {
                    ReleaseQuery(tracked);
                    tracked = {};
                    tracked.stamp = g_stamp;
                }
            }
            if (tracked.query == nullptr &&
                FAILED(device->CreateQuery(D3DQUERYTYPE_OCCLUSION, &tracked.query))) {
                tracked.query = nullptr;
                if (!g_queryFailed) {
                    g_queryFailed = true;
                    FCSE::ApiPointer()->Log("world draw: occlusion queries are not available - "
                                            "bullet impacts cannot be judged");
                }
                continue;
            }
            if (!tracked.inFlight) {
                tracked.query->Issue(D3DISSUE_BEGIN);
                device->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 2, quad, sizeof(Vertex));
                tracked.query->Issue(D3DISSUE_END);
                tracked.inFlight = true;
            }
            if (tracked.answered && tracked.visible) {
                g_visible.push_back({x, y, dot.pixels, dot.colour});
            }
        }
        for (auto it = g_tracked.begin(); it != g_tracked.end();) {
            if (it->second.stamp != g_stamp) {
                ReleaseQuery(it->second);
                it = g_tracked.erase(it);
            } else {
                ++it;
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
        bool dotsNow = false;
        if (!g_dotsHandled) {
            g_dotsHandled = true;
            if (g_frame.dots.empty()) {
                ForgetDots();
            } else {
                dotsNow = true;
            }
        }
        if (g_frame.lines.empty() && g_frame.triangles.empty() && !dotsNow) {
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
        if (dotsNow) {
            device->SetRenderState(D3DRS_COLORWRITEENABLE, 0);
            QueryDots(device, viewport, rows, camera, metresPerPixel);
        }

        saved->Apply();
        saved->Release();
    }

    struct ScreenVertex {
        float x;
        float y;
        float z;
        float rhw;
        uint32_t colour;
    };
    std::vector<ScreenVertex> g_screenVertices;

    // Draws the visible dots over the finished frame, in their exact colours. Runs at Present, with
    // the back buffer bound, whether or not the overlay is open.
    void ScreenDraw(IDirect3DDevice9* device) {
        g_dotsHandled = false;
        if (g_visible.empty()) {
            return;
        }
        g_screenVertices.clear();
        for (const Circle& circle : g_visible) {
            // Pixel centres sit on whole numbers here, half a pixel off the edges the dot was projected to.
            const float x = circle.x - 0.5f;
            const float y = circle.y - 0.5f;
            const float radius = circle.pixels * 0.5f;
            auto rim = [&](int segment) {
                const float angle = kTwoPi * static_cast<float>(segment) / kDotSegments;
                return ScreenVertex{x + std::cos(angle) * radius, y + std::sin(angle) * radius, 0.0f,
                                    1.0f, circle.colour};
            };
            const ScreenVertex centre = {x, y, 0.0f, 1.0f, circle.colour};
            ScreenVertex previous = rim(0);
            for (int segment = 1; segment <= kDotSegments; ++segment) {
                const ScreenVertex next = rim(segment);
                g_screenVertices.insert(g_screenVertices.end(), {centre, previous, next});
                previous = next;
            }
        }
        // Drawn once: a frame without a world pass, such as a loading screen, draws none.
        g_visible.clear();

        IDirect3DSurface9* target = nullptr;
        IDirect3DStateBlock9* saved = nullptr;
        if (FAILED(device->GetRenderTarget(0, &target)) || target == nullptr) {
            return;
        }
        D3DSURFACE_DESC desc = {};
        target->GetDesc(&desc);
        target->Release();
        if (FAILED(device->CreateStateBlock(D3DSBT_ALL, &saved))) {
            return;
        }

        const D3DVIEWPORT9 full = {0, 0, desc.Width, desc.Height, 0.0f, 1.0f};
        device->SetViewport(&full);
        device->SetVertexShader(nullptr);
        device->SetPixelShader(nullptr);
        device->SetTexture(0, nullptr);
        device->SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE);
        device->SetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);
        device->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
        device->SetRenderState(D3DRS_LIGHTING, FALSE);
        device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        device->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
        device->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
        device->SetRenderState(D3DRS_STENCILENABLE, FALSE);
        device->SetRenderState(D3DRS_FOGENABLE, FALSE);
        device->SetRenderState(D3DRS_SRGBWRITEENABLE, FALSE);
        device->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
        device->SetRenderState(D3DRS_COLORWRITEENABLE, 0xF);
        device->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
        device->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
        device->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
        device->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
        device->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);

        device->DrawPrimitiveUP(D3DPT_TRIANGLELIST, static_cast<UINT>(g_screenVertices.size() / 3),
                                g_screenVertices.data(), sizeof(ScreenVertex));
        saved->Apply();
        saved->Release();
    }

    int32_t __fastcall EndSceneDetour(void* self, void* unused) {
        const bool anyFill = std::any_of(g_fills.begin(), g_fills.end(), [](const auto& slot) {
            return slot.load(std::memory_order_relaxed) != nullptr;
        });
        auto* device = static_cast<IDirect3DDevice9*>(Dunia::CRenderDeviceD3D9::Direct3DDevice(self));
        D3DVIEWPORT9 viewport = {};
        if (!anyFill) {
            ForgetDots();
        }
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
    Renderer::AddDraw(&ScreenDraw, &ForgetDots);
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
