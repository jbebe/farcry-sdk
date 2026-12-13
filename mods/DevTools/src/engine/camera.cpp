// The camera monitor, and the free camera prototype it can be asked for.
#include "engine/camera.h"

#include "dunia/entity.h"
#include "dunia/render.h"
#include "engine/clock.h"
#include "engine/entity.h"
#include "engine/player.h"
#include "fcse_api.h"

#include <cstring>

namespace {
    namespace CCameraComponent = Dunia::CCameraComponent;
    namespace CTerminalCameraMonitor = Dunia::CTerminalCameraMonitor;

    constexpr size_t kSetFocusSlot = 0x78 / sizeof(void*);

    // CCameraFreeComponent; CCameraGhostComponent derives from it without adding fields.
    constexpr ptrdiff_t kMoveForward = 0xB4;
    constexpr ptrdiff_t kMoveStrafe = 0xB8;
    constexpr ptrdiff_t kMoveVertical = 0xBC;
    constexpr ptrdiff_t kLookYaw = 0xC0;
    constexpr ptrdiff_t kLookPitch = 0xC4;
    constexpr ptrdiff_t kSpeed = 0xC8;
    constexpr ptrdiff_t kSpeedAdjust = 0xCC;

    // The pooled render camera, a CSceneCamera: its pitch, roll and yaw.
    // See docs/docs/engine-internals/first-person-aiming.md.
    constexpr ptrdiff_t kRenderCameraEuler = 0x6C;

    using SetFocusFn = void(__fastcall*)(void* camera, void* unused, void* entityRef);
    using FreeCameraUpdateFn = void(__fastcall*)(void* self, void* unused, float delta,
                                                 uint32_t flags);

    FCSE::Relocation<FreeCameraUpdateFn> g_freeCameraUpdate{FCSE::Uplay(0x00692050)};

    FreeCameraUpdateFn g_originalFreeCameraUpdate = nullptr;
    DevTools::Camera::UpdateFn g_onUpdate = nullptr;

    float* Axis(void* camera, ptrdiff_t offset) {
        return &Dunia::Field<float>(camera, offset);
    }

    // ECX is the component's second base rather than its start, four bytes in.
    void __fastcall FreeCameraUpdateDetour(void* self, void* unused, float delta, uint32_t flags) {
        if (g_onUpdate != nullptr) {
            g_onUpdate(static_cast<uint8_t*>(self) - CCameraComponent::kSecondBase);
        }
        // Real time while the clock is stopped, so the free camera still flies.
        g_originalFreeCameraUpdate(self, unused,
                                   DevTools::Clock::Stopped() ? DevTools::Clock::RealDelta() : delta,
                                   flags);
    }
}

namespace DevTools::Camera {

void Install() {
    const FCSE_PluginAPI* api = FCSE::ApiPointer();

    if (!CTerminalCameraMonitor::SetCamera || !CTerminalCameraMonitor::GetCamera) {
        api->Log("camera: the camera monitor's entry points were not found in this build");
        return;
    }

    if (!g_freeCameraUpdate ||
        !api->Hook(reinterpret_cast<void*>(g_freeCameraUpdate.address()),
                   reinterpret_cast<void*>(&FreeCameraUpdateDetour),
                   reinterpret_cast<void**>(&g_originalFreeCameraUpdate))) {
        api->Log("camera: the free camera's update was not hooked - a free camera would not steer");
    }
}

void* Active(void* monitor) {
    return (monitor != nullptr && CTerminalCameraMonitor::GetCamera)
               ? CTerminalCameraMonitor::GetCamera(monitor, nullptr)
               : nullptr;
}

void ActivateByName(void* monitor, const char* name) {
    if (monitor != nullptr && CTerminalCameraMonitor::SetCamera) {
        CTerminalCameraMonitor::SetCamera(monitor, nullptr, name, true);
    }
}

uint8_t* Locked(void* monitor) {
    return monitor != nullptr ? static_cast<uint8_t*>(monitor) + CTerminalCameraMonitor::kLocked
                              : nullptr;
}

void SnapToFocus(void* monitor, void* camera) {
    if (camera == nullptr) {
        return;
    }

    void* ref = Entity::AcquireFocusRef(monitor);
    if (ref == nullptr) {
        return;
    }

    if (Dunia::CEntityProxy::EntityOf(ref) != nullptr) {
        // Taken by value: the callee drops this reference, leaving the one acquired above.
        Entity::AddRef(ref);

        Dunia::Slot<SetFocusFn>(camera, kSetFocusSlot)(camera, nullptr, ref);
    }

    Entity::ReleaseRef(ref);
}

bool CurrentView(void* monitor, View& view) {
    void* camera = CCameraComponent::ModifySceneCamera ? Active(monitor) : nullptr;
    auto* render = camera != nullptr ? CCameraComponent::ModifySceneCamera(camera, nullptr) : nullptr;
    if (render == nullptr) {
        return false;
    }
    std::memcpy(view.position, &Dunia::CSceneCamera::Position(render), sizeof(view.position));
    std::memcpy(&view.pitch, render + kRenderCameraEuler, 3 * sizeof(float));
    view.fov = Dunia::Field<float>(render, Dunia::CSceneCamera::kFieldOfView);
    return true;
}

void ClearAxes(void* camera) {
    if (camera == nullptr) {
        return;
    }

    SetMove(camera, 0.0f, 0.0f, 0.0f);
    SetLook(camera, 0.0f, 0.0f);
    *Axis(camera, kSpeedAdjust) = 0.0f;
}

void SetMove(void* camera, float forward, float strafe, float vertical) {
    *Axis(camera, kMoveForward) = forward;
    *Axis(camera, kMoveStrafe) = strafe;
    *Axis(camera, kMoveVertical) = vertical;
}

void SetLook(void* camera, float yaw, float pitch) {
    *Axis(camera, kLookYaw) = yaw;
    *Axis(camera, kLookPitch) = pitch;
}

void SetSpeed(void* camera, float metresPerSecond) {
    *Axis(camera, kSpeed) = metresPerSecond;
}

void OnUpdate(UpdateFn fn) { g_onUpdate = fn; }

}
