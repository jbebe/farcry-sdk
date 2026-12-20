#include "engine/frame.h"

#include "engine/com.h"
#include "engine/engine_device.h"
#include "engine/memory.h"
#include "fcse_api.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace {
    // The engine device's EndScene, __thiscall taking only `this`, declared __fastcall because MSVC
    // will not let a free function be __thiscall.
    using EndSceneFn = HRESULT(__fastcall*)(void* self);

    // Its whole body, which the address library lacks; the first seven bytes, the ones another
    // plugin's hook overwrites, are wildcards.
    FCSE::Relocation<EndSceneFn> g_endScene{FCSE::Pattern(
        "?? ?? ?? ?? ?? ?? ?? 8B 41 38 8B 08 8B 91 A8 00 00 00 50 FF D2 C3")};
    EndSceneFn g_originalEndScene = nullptr;

    constexpr float kSkyPassMinZ = 0.9f;

    AimingOverhaul::Frame::PassFn g_onScenePass = nullptr;
    // The composite's callbacks, in the order they run.
    std::array<AimingOverhaul::Frame::CompositeFn, 8> g_onComposites = {};
    size_t g_composites = 0;

    // The viewport provider's registers the world camera is read from.
    constexpr UINT kProjectionRegister = 8;
    constexpr UINT kCameraPositionRegister = 45;
    constexpr UINT kCameraDirectionRegister = 46;
    constexpr UINT kCameraRightRegister = 53;
    constexpr UINT kCameraUpRegister = 54;
    constexpr UINT kCameraRegisters = kCameraUpRegister + 1 - kProjectionRegister;
    constexpr float kUnitTolerance = 0.02f;

    AimingOverhaul::Frame::Camera g_camera;

    uint32_t g_passSerial = 0;
    uint32_t g_frame = 0;
    bool g_pastSky = false;
    UINT g_width = 0;
    UINT g_height = 0;

    struct SurfaceRef {
        IDirect3DSurface9* surface = nullptr;
        ~SurfaceRef() { AimingOverhaul::Release(surface); }
    };

    bool IsUnit(const float* v) {
        return std::fabs(v[0] * v[0] + v[1] * v[1] + v[2] * v[2] - 1.0f) < kUnitTolerance;
    }

    // Reads the world camera off the registers the sky pass leaves bound, once a frame.
    void ReadCamera(IDirect3DDevice9* device) {
        float registers[kCameraRegisters * 4];
        if (g_camera.frame == g_frame ||
            FAILED(device->GetVertexShaderConstantF(kProjectionRegister, registers,
                                                    kCameraRegisters))) {
            return;
        }
        const auto at = [&](UINT index) { return registers + (index - kProjectionRegister) * 4; };
        AimingOverhaul::Frame::Camera camera = {};
        std::copy(at(kCameraPositionRegister), at(kCameraPositionRegister) + 3, camera.position);
        std::copy(at(kCameraDirectionRegister), at(kCameraDirectionRegister) + 3, camera.direction);
        std::copy(at(kCameraRightRegister), at(kCameraRightRegister) + 3, camera.right);
        std::copy(at(kCameraUpRegister), at(kCameraUpRegister) + 3, camera.up);
        camera.scaleX = at(kProjectionRegister)[0];
        camera.scaleY = at(kProjectionRegister + 1)[1];
        if (IsUnit(camera.direction) && IsUnit(camera.right) && IsUnit(camera.up) &&
            camera.scaleX > 0.0f && camera.scaleY > 0.0f) {
            camera.frame = g_frame;
            g_camera = camera;
        }
    }

    void Observe(IDirect3DDevice9* device) {
        if (device->TestCooperativeLevel() != D3D_OK) {
            return;
        }
        SurfaceRef target;
        SurfaceRef backBuffer;
        if (FAILED(device->GetRenderTarget(0, &target.surface)) || target.surface == nullptr ||
            FAILED(device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &backBuffer.surface)) ||
            backBuffer.surface == nullptr) {
            return;
        }
        D3DSURFACE_DESC targetDesc = {};
        D3DSURFACE_DESC backBufferDesc = {};
        target.surface->GetDesc(&targetDesc);
        backBuffer.surface->GetDesc(&backBufferDesc);
        g_width = backBufferDesc.Width;
        g_height = backBufferDesc.Height;

        SurfaceRef depth;
        const bool haveDepth =
            SUCCEEDED(device->GetDepthStencilSurface(&depth.surface)) && depth.surface != nullptr;
        const bool toBackBuffer = target.surface == backBuffer.surface;
        if (toBackBuffer && !haveDepth) {
            for (size_t i = 0; i < g_composites; ++i) {
                g_onComposites[i](device, target.surface);
            }
            g_pastSky = false;
            g_frame++;
            return;
        }
        if (toBackBuffer || !haveDepth || targetDesc.Width != backBufferDesc.Width ||
            targetDesc.Height != backBufferDesc.Height) {
            return;
        }

        D3DVIEWPORT9 viewport = {};
        if (SUCCEEDED(device->GetViewport(&viewport)) && viewport.MinZ >= kSkyPassMinZ) {
            g_pastSky = true;
            ReadCamera(device);
        }
        g_onScenePass({device, target.surface, g_passSerial});
    }

    HRESULT __fastcall EndSceneDetour(void* self) {
        Observe(AimingOverhaul::EngineDevice::Direct3D(self));
        g_passSerial++;
        return g_originalEndScene(self);
    }
}

bool AimingOverhaul::Frame::Install(PassFn onScenePass, CompositeFn onComposite) {
    g_onScenePass = onScenePass;
    AddComposite(onComposite);
    return Hook(g_endScene.address(), &EndSceneDetour, &g_originalEndScene);
}

void AimingOverhaul::Frame::AddComposite(CompositeFn onComposite) {
    if (g_composites < g_onComposites.size()) {
        g_onComposites[g_composites++] = onComposite;
    } else {
        FCSE::ApiPointer()->Log("frame: the composite list is full, so a screen layer is not drawn");
    }
}

uint32_t AimingOverhaul::Frame::PassSerial() {
    return g_passSerial;
}

uint32_t AimingOverhaul::Frame::Number() {
    return g_frame;
}

bool AimingOverhaul::Frame::PastSky() {
    return g_pastSky;
}

const AimingOverhaul::Frame::Camera& AimingOverhaul::Frame::WorldCamera() {
    return g_camera;
}

UINT AimingOverhaul::Frame::Width() {
    return g_width;
}

UINT AimingOverhaul::Frame::Height() {
    return g_height;
}

bool AimingOverhaul::Frame::Project(const Camera& camera, const float point[3], float pixel[2],
                                    float& depth, float nearest) {
    depth = 0.0f;
    float x = 0.0f;
    float y = 0.0f;
    for (int i = 0; i < 3; i++) {
        const float rel = point[i] - camera.position[i];
        depth += rel * camera.direction[i];
        x += rel * camera.right[i];
        y += rel * camera.up[i];
    }
    if (depth < nearest) {
        return false;
    }
    pixel[0] = (camera.scaleX * x / depth * 0.5f + 0.5f) * static_cast<float>(g_width);
    pixel[1] = (0.5f - camera.scaleY * y / depth * 0.5f) * static_cast<float>(g_height);
    return true;
}
