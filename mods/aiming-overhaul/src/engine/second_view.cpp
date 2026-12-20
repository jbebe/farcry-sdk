#include "engine/second_view.h"

#include "engine/com.h"
#include "engine/frame.h"
#include "engine/memory.h"
#include "engine/plain_copy.h"
#include "fcse_api.h"

#include <cstddef>
#include <cstdint>

namespace {
    using AimingOverhaul::Field;

    // All __thiscall, which a free function spells __fastcall with an unused EDX.
    using ViewCtorFn = void(__fastcall*)(uint8_t* view, void* unused);
    using CameraCopyFn = uint8_t*(__fastcall*)(uint8_t* to, void* unused, const uint8_t* from);
    using CameraUpdateFn = void(__fastcall*)(uint8_t* camera, void* unused);
    using QueryFn = void(__fastcall*)(uint8_t* renderer, void* unused, uint8_t* view,
                                      uint8_t* viewport, float killScale);
    using RenderFn = void(__fastcall*)(uint8_t* renderer, void* unused, uint8_t* view,
                                       uint32_t entityIndex, uint32_t entitySerial,
                                       uint8_t* viewport, uint8_t* component, float lodScale,
                                       float killScale, float detailScale, float effect,
                                       uint32_t states0, uint32_t states1, uint32_t states2,
                                       uint32_t states3, void* passState);
    using PopFn = void(__fastcall*)(uint8_t* renderer, void* unused);

    // CSceneRenderer::PrepareFrameGraph, from the call that draws the water's reflection to the
    // instruction after it.
    FCSE::Relocation<uint8_t*> g_reflectionDrawn{FCSE::Pattern(
        "52 E8 ?? ?? ?? ?? 8D 8C 24 E0 00 00 00 51 8B 8B 90 03 00 00 E8")};
    constexpr size_t kAfterCall = 6;

    FCSE::Relocation<ViewCtorFn> g_viewCtor{FCSE::Uplay(0x003A2C30)};
    FCSE::Relocation<CameraCopyFn> g_cameraAssign{FCSE::Uplay(0x0033AEA0)};
    FCSE::Relocation<CameraCopyFn> g_cameraCopy{FCSE::Uplay(0x0039FEA0)};
    FCSE::Relocation<CameraUpdateFn> g_cameraUpdate{FCSE::Uplay(0x0040C800)};
    FCSE::Relocation<QueryFn> g_query{FCSE::Uplay(0x003A8450)};
    FCSE::Relocation<RenderFn> g_render{FCSE::Uplay(0x003A3250)};
    FCSE::Relocation<PopFn> g_pop{FCSE::Uplay(0x003A1EF0)};

    // PrepareFrameGraph's frame at the hook: EBX the scene renderer, EBP its arguments, ESP its
    // locals.
    constexpr ptrdiff_t kEntityIndex = 0x08;
    constexpr ptrdiff_t kEntitySerial = 0x0C;
    constexpr ptrdiff_t kViewport = 0x10;
    constexpr ptrdiff_t kDetailScale = 0x24;
    constexpr ptrdiff_t kCameraComponent = 0x48;
    constexpr ptrdiff_t kEffect = 0x78;

    // CSceneRenderer: its config, the reflection renderer's holder, and the render-state handles
    // the reflection is drawn with.
    constexpr ptrdiff_t kSceneConfig = 0x2C;
    constexpr ptrdiff_t kReflectionHolder = 0x38;
    constexpr ptrdiff_t kRenderStates = 0x88;

    // The scene config's level-of-detail and kill-distance scales, and the viewport's.
    constexpr ptrdiff_t kConfigLodScale = 0x6B4;
    constexpr ptrdiff_t kConfigKillScale = 0x6B8;
    constexpr ptrdiff_t kViewportLodScale = 0x34;
    constexpr ptrdiff_t kViewportKillScale = 0x38;

    // CWaterReflectionRenderer: its config, the colour it last drew and its target pool scope.
    constexpr ptrdiff_t kReflectionConfig = 0x0C;
    constexpr ptrdiff_t kDrawnColour = 0x20;
    constexpr ptrdiff_t kPoolScope = 0x24;
    // Its config: the reflection's size and multisampling.
    constexpr ptrdiff_t kTargetWidth = 0x598;
    constexpr ptrdiff_t kTargetHeight = 0x59C;
    constexpr ptrdiff_t kTargetSamples = 0x5A4;
    // An engine texture wrapper's Direct3D texture.
    constexpr ptrdiff_t kWrappedTexture = 0x18;

    // CCamera: the field of view in radians, and whether the clip plane is a seventh frustum plane.
    constexpr ptrdiff_t kFieldOfView = 0x228;
    constexpr ptrdiff_t kClipPlaneOn = 0x348;
    // The camera component: its render camera, and the camera it is culled with.
    constexpr ptrdiff_t kRenderCamera = 0x20;
    constexpr ptrdiff_t kCullingCamera = 0x3F0;
    constexpr size_t kComponentSize = 0x830;

    // SWaterReflectionView: its camera, scissor, clip plane, tint, quality and the smallest object
    // radius drawn.
    constexpr size_t kViewSize = 0x870;
    constexpr ptrdiff_t kViewCamera = 0x3D0;
    constexpr ptrdiff_t kViewScissor = 0x7A0;
    constexpr ptrdiff_t kViewClipPlane = 0x830;
    constexpr ptrdiff_t kViewTint = 0x850;
    constexpr ptrdiff_t kViewQuality = 0x868;
    constexpr ptrdiff_t kViewSmallest = 0x86C;

    // The second view's size as a share of the screen's, its detail on the reflection's scale of
    // 2 to 7, and the radius in metres below which an object is left out.
    constexpr UINT kShare = 2;
    constexpr int kQuality = 5;
    constexpr float kSmallestObject = 0.5f;

    // The reflection's objects collector, at the test of a near model's list: `cmp [near list], 0`,
    // whose zero takes the collector on to the next object. And where that goes, found from the jump
    // after it, and whether the second view is being drawn.
    FCSE::Relocation<uint8_t*> g_nearTest{FCSE::Pattern(
        "F6 47 4C 02 74 ?? 83 7C 24 60 00 0F 84 ?? ?? ?? ?? 80 7C 24 12 00")};
    constexpr size_t kNearCompare = 6;
    constexpr size_t kNearJump = 11;
    uintptr_t g_nextObject = 0;
    bool g_drawing = false;

    // Holds g_drawing up while the second view is collected and drawn.
    struct Drawing {
        Drawing() { g_drawing = true; }
        ~Drawing() { g_drawing = false; }
    };

    // The second view has no first-person gun or arms, which the main pass draws sharp in their own
    // place: a near model is left uncollected, as when the list is nought, which the sort at the end
    // of the call still finds valid.
    void SkipNearModel(FCSE_MidHookContext* ctx) {
        if (g_drawing) {
            ctx->eip = g_nextObject;
        }
    }

    AimingOverhaul::SecondView::WantFn g_want = nullptr;
    alignas(16) uint8_t g_view[kViewSize];
    alignas(16) uint8_t g_component[kComponentSize];

    AimingOverhaul::PlainCopy g_copy{"second view"};
    uint32_t g_drawnFrame = AimingOverhaul::Frame::kNever;

    // The reflection renderer's last colour, copied into a texture of our own.
    bool Copy(uint8_t* renderer) {
        uint8_t* wrapper = Field<uint8_t*>(renderer, kDrawnColour);
        IDirect3DTexture9* texture =
            wrapper != nullptr ? Field<IDirect3DTexture9*>(wrapper, kWrappedTexture) : nullptr;
        IDirect3DSurface9* surface = nullptr;
        if (texture == nullptr || FAILED(texture->GetSurfaceLevel(0, &surface))) {
            return false;
        }
        IDirect3DDevice9* device = nullptr;
        texture->GetDevice(&device);
        const bool copied = g_copy.Take(device, surface) != nullptr;
        AimingOverhaul::Release(device);
        AimingOverhaul::Release(surface);
        return copied;
    }

    // Draws the second view through the reflection renderer, with the player's camera at `fov`,
    // putting back everything the renderer keeps for the water's own reflection.
    void Draw(FCSE_MidHookContext* ctx, uint8_t* component, float fov) {
        uint8_t* scene = reinterpret_cast<uint8_t*>(ctx->ebx);
        uint8_t* frame = reinterpret_cast<uint8_t*>(ctx->ebp);
        uint8_t* stack = reinterpret_cast<uint8_t*>(ctx->esp);
        uint8_t* holder = Field<uint8_t*>(scene, kReflectionHolder);
        uint8_t* renderer = holder != nullptr ? Field<uint8_t*>(holder, kReflectionHolder) : nullptr;
        if (renderer == nullptr) {
            return;
        }
        uint8_t* config = Field<uint8_t*>(renderer, kReflectionConfig);
        uint8_t* sceneConfig = Field<uint8_t*>(scene, kSceneConfig);
        uint8_t* viewport = Field<uint8_t*>(frame, kViewport);
        // The scene's own scales without the zoom, which would otherwise thin the view out.
        const float lodScale = Field<float>(sceneConfig, kConfigLodScale) *
                               Field<float>(viewport, kViewportLodScale);
        const float killScale = Field<float>(sceneConfig, kConfigKillScale) *
                                Field<float>(viewport, kViewportKillScale);
        const int width = static_cast<int>(AimingOverhaul::Frame::Width() / kShare);
        const int height = static_cast<int>(AimingOverhaul::Frame::Height() / kShare);

        g_viewCtor(g_view, nullptr);
        uint8_t* camera = g_view + kViewCamera;
        g_cameraAssign(camera, nullptr, component + kRenderCamera);
        Field<float>(camera, kFieldOfView) = fov;
        Field<uint8_t>(camera, kClipPlaneOn) = 0;
        g_cameraUpdate(camera, nullptr);
        int* scissor = &Field<int>(g_view, kViewScissor);
        scissor[0] = 0;
        scissor[1] = 0;
        scissor[2] = width;
        scissor[3] = height;
        float* plane = &Field<float>(g_view, kViewClipPlane);
        plane[0] = plane[1] = plane[2] = 0.0f;
        plane[3] = 1.0f;
        float* tint = &Field<float>(g_view, kViewTint);
        tint[0] = tint[1] = tint[2] = 1.0f;
        Field<int>(g_view, kViewQuality) = kQuality;
        Field<float>(g_view, kViewSmallest) = kSmallestObject;
        g_cameraCopy(g_component + kRenderCamera, nullptr, camera);
        g_cameraCopy(g_component + kCullingCamera, nullptr, camera);

        const int savedWidth = Field<int>(config, kTargetWidth);
        const int savedHeight = Field<int>(config, kTargetHeight);
        const int savedSamples = Field<int>(config, kTargetSamples);
        uint8_t* const savedColour = Field<uint8_t*>(renderer, kDrawnColour);
        const int savedScope = Field<int>(renderer, kPoolScope);
        Field<int>(config, kTargetWidth) = width;
        Field<int>(config, kTargetHeight) = height;
        Field<int>(config, kTargetSamples) = 0;

        {
            const Drawing drawing;
            g_query(renderer, nullptr, g_view, viewport, killScale);
            const uint32_t* states = &Field<uint32_t>(scene, kRenderStates);
            g_render(renderer, nullptr, g_view, Field<uint32_t>(frame, kEntityIndex),
                     Field<uint32_t>(frame, kEntitySerial), viewport, g_component, lodScale, killScale,
                     Field<float>(frame, kDetailScale), Field<float>(stack, kEffect), states[0],
                     states[1], states[2], states[3], reinterpret_cast<void*>(ctx->esi));
        }
        if (Copy(renderer)) {
            g_drawnFrame = AimingOverhaul::Frame::Number();
        }
        g_pop(renderer, nullptr);

        Field<uint8_t*>(renderer, kDrawnColour) = savedColour;
        Field<int>(renderer, kPoolScope) = savedScope;
        Field<int>(config, kTargetWidth) = savedWidth;
        Field<int>(config, kTargetHeight) = savedHeight;
        Field<int>(config, kTargetSamples) = savedSamples;
    }

    void OnReflectionDrawn(FCSE_MidHookContext* ctx) {
        uint8_t* component = Field<uint8_t*>(reinterpret_cast<uint8_t*>(ctx->esp), kCameraComponent);
        if (component == nullptr) {
            return;
        }
        const float fov = g_want(Field<float>(component + kRenderCamera, kFieldOfView));
        if (fov > 0.0f) {
            Draw(ctx, component, fov);
        }
    }
}

bool AimingOverhaul::SecondView::Install(WantFn want) {
    const FCSE_PluginAPI* api = FCSE::ApiPointer();
    if (!g_reflectionDrawn || !g_viewCtor || !g_cameraAssign || !g_cameraCopy || !g_cameraUpdate ||
        !g_query || !g_render || !g_pop) {
        api->Log("second view: the reflection renderer was not found in this build");
        return false;
    }
    g_want = want;
    if (g_nearTest) {
        const uint8_t* jump = g_nearTest.get() + kNearJump;
        g_nextObject = reinterpret_cast<uintptr_t>(jump + 6) + *reinterpret_cast<const int32_t*>(jump + 2);
        if (!api->MidHook(g_nearTest.get() + kNearCompare, &SkipNearModel)) {
            g_nextObject = 0;
        }
    }
    if (g_nextObject == 0) {
        api->Log("second view: the first-person gun cannot be kept out of it, so it shows behind the lens");
    }
    return api->MidHook(g_reflectionDrawn.get() + kAfterCall, &OnReflectionDrawn);
}

IDirect3DTexture9* AimingOverhaul::SecondView::Latest() {
    return g_drawnFrame == Frame::Number() ? g_copy.Texture() : nullptr;
}

void AimingOverhaul::SecondView::ReleaseDeviceObjects() {
    g_copy.Release();
    g_drawnFrame = Frame::kNever;
}
