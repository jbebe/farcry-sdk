// The engine's Direct3D 9 device and the cameras it draws from.
#pragma once

#include <cstddef>
#include <cstdint>

#include "dunia/memory.h"
#include "fcse_api.h"

namespace Dunia::CRenderDeviceD3D9 {

// The IDirect3DDevice9 the engine's device holds.
inline constexpr ptrdiff_t kDirect3DDevice = 0x38;

// The IDirect3DDevice9 of the engine's device `device`.
inline void* Direct3DDevice(const void* device) {
    return Field<void*>(device, kDirect3DDevice);
}

// Resets the Direct3D device and the engine's state around it; true when Direct3D's Reset
// succeeded.
using ResetFn = bool(__fastcall*)(void* device, void* unused);
inline FCSE::Relocation<ResetFn> Reset{FCSE::Uplay(0x00422630)};

// Clears the engine's in-scene flag, then ends Direct3D's scene; the first seven bytes are that
// flag's store.
using EndSceneFn = int32_t(__fastcall*)(void* device, void* unused);
inline FCSE::Relocation<EndSceneFn> EndScene{
    FCSE::Pattern("?? ?? ?? ?? ?? ?? ?? 8B 41 38 8B 08 8B 91 A8 00 00 00 50 FF D2 C3")};

// Sends the shader constants changed since the last draw to Direct3D, then draws. `type` is an
// index into the engine's own table of Direct3D primitive types. Returns Direct3D's HRESULT.
using DrawPrimitiveFn = int32_t(__fastcall*)(void* device, void* unused, uint32_t type,
                                             uint32_t startVertex, uint32_t primitiveCount);
inline FCSE::Relocation<DrawPrimitiveFn> DrawPrimitive{FCSE::Uplay(0x00423A70)};

// The same for an indexed draw.
using DrawIndexedPrimitiveFn = int32_t(__fastcall*)(void* device, void* unused, uint32_t type,
                                                    int32_t baseVertexIndex,
                                                    uint32_t minVertexIndex, uint32_t numVertices,
                                                    uint32_t startIndex, uint32_t primitiveCount);
inline FCSE::Relocation<DrawIndexedPrimitiveFn> DrawIndexedPrimitive{FCSE::Uplay(0x00423AF0)};

}

namespace Dunia::CTextureD3D9 {

// The IDirect3DTexture9 the engine's texture wraps.
inline constexpr ptrdiff_t kDirect3DTexture = 0x18;

}

namespace Dunia::CTerminalCameraMonitor {

// A byte; while it is nonzero the monitor does not switch cameras.
inline constexpr ptrdiff_t kLocked = 0x14;

// The camera component of the monitor's active camera, or null.
using GetCameraFn = void*(__fastcall*)(void* monitor, void* unused);
inline FCSE::Relocation<GetCameraFn> GetCamera{FCSE::Uplay(0x0057C1B0)};

// Makes the camera entity named `name` the active one, unless the monitor is locked; `cancelBlend`
// ends the blend into it at once.
using SetCameraFn = void(__fastcall*)(void* monitor, void* unused, const char* name,
                                      bool cancelBlend);
inline FCSE::Relocation<SetCameraFn> SetCamera{FCSE::Uplay(0x0057CDE0)};

}

namespace Dunia::CCameraComponent {

// An Update's `this` is the component's second base, this far in.
inline constexpr ptrdiff_t kSecondBase = 4;

// The field of view the component's scene camera is set to, in radians.
inline constexpr ptrdiff_t kFieldOfView = 0x70;

// The component's CSceneCamera, which it may then change.
using ModifySceneCameraFn = uint8_t*(__fastcall*)(void* component, void* unused);
inline FCSE::Relocation<ModifySceneCameraFn> ModifySceneCamera{FCSE::Uplay(0x00504CE0)};

// Takes its second base, and runs the component's blend and field of view into its scene camera.
using UpdateFn = void(__fastcall*)(void* secondBase, void* unused, float seconds, uint32_t flags);
inline FCSE::Relocation<UpdateFn> Update{FCSE::Uplay(0x00504D50)};

}

namespace Dunia::CCameraPawnComponent {

// The first-person camera's Update, on its second base.
inline FCSE::Relocation<CCameraComponent::UpdateFn> Update{FCSE::Uplay(0x00693C00)};

}

namespace Dunia::CCameraThirdComponent {

// The third-person camera's Update, on its second base.
inline FCSE::Relocation<CCameraComponent::UpdateFn> Update{FCSE::Uplay(0x00695BC0)};

}

namespace Dunia::CSceneCamera {

// Where the camera is, in the world.
inline constexpr ptrdiff_t kPosition = 0x08;

// The field of view in radians.
inline constexpr ptrdiff_t kFieldOfView = 0x28;

inline Vec3& Position(const void* camera) {
    return Field<Vec3>(camera, kPosition);
}

}

namespace Dunia::RenderProfile {

// The camera's widescreen test, which loads the profile's global first.
inline FCSE::Relocation<uint8_t*> WidescreenTest{FCSE::Pattern(
    "8B 0D ?? ?? ?? ?? 83 79 40 00 0F 84 C4 00 00 00 E8 ?? ?? ?? ?? F3 0F 10 40 10")};

// WidescreenFOV, a dword flag: clear, the field of view is the screen's horizontal angle; set, a
// 4:3 screen's.
inline constexpr ptrdiff_t kWidescreenFov = 0x40;

// The engine's stretch of a 4:3 angle on a wide screen: y = tan(angle / 2) * 0.75.
inline constexpr float kWidescreenStretch = 0.75f;

// The live render profile, the block the engine's graphics settings live in, or null before the
// engine has made one or where WidescreenTest was not found.
inline uint8_t* Get() {
    // Into the match, the disp32 of `mov ecx,[render profile]`.
    static uint8_t** const global =
        WidescreenTest ? *reinterpret_cast<uint8_t***>(WidescreenTest.address() + 2) : nullptr;
    return global != nullptr ? *global : nullptr;
}

// Whether the engine stretches a 4:3 angle (WidescreenFOV set); true where the profile cannot be
// read, that being the setting's default.
inline bool Stretched() {
    const uint8_t* profile = Get();
    return profile == nullptr || Field<uint32_t>(profile, kWidescreenFov) != 0;
}

}
