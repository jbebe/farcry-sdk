// The engine's scene lights: a light's fields, and the container the player's vehicle keeps its
// headlight in, read out of CVehicleTypeWheeled::EnableFrontHeadlights's instructions.
#pragma once

#include <cstddef>
#include <cstdint>

#include "dunia/memory.h"
#include "fcse_api.h"

namespace Dunia::CSceneLight {

inline constexpr ptrdiff_t kType = 0x04;
inline constexpr ptrdiff_t kEnabled = 0x08;
inline constexpr ptrdiff_t kPosition = 0x0C;
inline constexpr ptrdiff_t kDirection = 0x18;
inline constexpr ptrdiff_t kUp = 0x24;
inline constexpr ptrdiff_t kRange = 0x30;
inline constexpr ptrdiff_t kColour = 0x34;
inline constexpr ptrdiff_t kIntensity = 0x40;
inline constexpr ptrdiff_t kCastShadow = 0x48;
inline constexpr ptrdiff_t kShadowFactor = 0x4C;
// Radians.
inline constexpr ptrdiff_t kOuterAngle = 0x5C;
inline constexpr ptrdiff_t kInnerAngle = 0x60;
// llgLightGroup, a bitmask, 0x80 as made: a draw takes the light only where it shares a bit with the
// draw's own mask (RealTree batches 0x89, their instances 0x85, graphic objects 0x83).
inline constexpr ptrdiff_t kLightGroup = 0x64;

inline constexpr int32_t kSpot = 3;

}

namespace Dunia::CSceneObjectContainer {

// A light's place in the container.
struct Handle {
    int32_t index;
    int32_t generation;
};

using CreateObjectFn = Handle*(__thiscall*)(void* container, Handle* out, bool flag);
// The light, writable, and marked for the renderer to pick up.
using ModifyOriginalFn = uint8_t*(__thiscall*)(void* container, Handle* handle, bool flag);
using DestroyObjectFn = void(__thiscall*)(void* container, int32_t index, int32_t generation);

inline FCSE::Relocation<DestroyObjectFn> DestroyObject{FCSE::Uplay(0x00459550)};

// CVehicleTypeWheeled::EnableFrontHeadlights: `mov ecx, <container>` with its immediate at
// +0x42, then `call CreateObject` at +0x46 and `call ModifyOriginal` at +0x5F.
inline FCSE::Relocation<uint8_t*> EnableFrontHeadlights{FCSE::Uplay(0x001AE6C0)};
inline constexpr size_t kContainerImmediate = 0x42;
inline constexpr size_t kCreateCall = 0x46;
inline constexpr size_t kModifyCall = 0x5F;

// The scene light container and its two calls.
struct Lights {
    void* container = nullptr;
    CreateObjectFn create = nullptr;
    ModifyOriginalFn modify = nullptr;
};

// Read out of EnableFrontHeadlights; false where its instructions are not as above.
inline bool FindLights(Lights& out) {
    constexpr uint8_t kMovEcx = 0xB9;
    constexpr uint8_t kCall = 0xE8;
    const uint8_t* code = EnableFrontHeadlights.get();
    if (code == nullptr || code[kContainerImmediate - 1] != kMovEcx || code[kCreateCall] != kCall ||
        code[kModifyCall] != kCall || !DestroyObject) {
        return false;
    }
    out.container = Field<void*>(code, kContainerImmediate);
    out.create = CallTarget<CreateObjectFn>(code + kCreateCall);
    out.modify = CallTarget<ModifyOriginalFn>(code + kModifyCall);
    return true;
}

}
