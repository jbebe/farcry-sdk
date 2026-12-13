// Entities, their components and posed skeletons, by offset.
#include "engine/entity.h"

#include "dunia/entity.h"
#include "engine/memory.h"
#include "fcse_api.h"

#include <cstring>

namespace {
    using Wristwatch::Field;

    using LockFn = void(__fastcall*)(uint8_t* entity, void* unused);
    using GetComponentFn = uint8_t*(__fastcall*)(uint8_t* entity, void* unused, const uint32_t* classId);
    using GraphicSkeletonFn = uint8_t*(__fastcall*)(uint8_t* graphic);
    using BindFn = void(__fastcall*)(uint8_t* parent, void* unused, uint8_t* child, const uint32_t* bone, int zero,
                                     int no);
    using SetMatrixFn = void(__fastcall*)(uint8_t* entity, void* unused, const float* frame, void* component);
    using SetVisibleFn = void(__fastcall*)(uint8_t* entity, void* unused, bool visible);

    FCSE::Relocation<LockFn> g_lock{FCSE::Uplay(0x004DD4F0)};
    FCSE::Relocation<GetComponentFn> g_getComponent{FCSE::Uplay(0x004E2CC0)};
    // CEntity::Bind, which takes the child's handle by value and lets go of it.
    FCSE::Relocation<BindFn> g_bind{FCSE::Uplay(0x004E11B0)};
    FCSE::Relocation<SetMatrixFn> g_setMatrix{FCSE::Uplay(0x004DF440)};
    FCSE::Relocation<SetVisibleFn> g_setVisible{FCSE::Pattern(
        "53 8B 5C 24 08 33 C0 8A E3 56 8B F1 57 33 FF 33 46 70 25 00 01 00 00 31 46 70")};

    constexpr uint32_t kGraphicComponent = FCSE::Crc32("CGraphicComponent");
    constexpr ptrdiff_t kHandleEntity = 0x0C;
    constexpr ptrdiff_t kHandleCount = 0x08;
    constexpr ptrdiff_t kEntityFlags = 0x70;
    constexpr uint32_t kBound = 0x400;
    constexpr size_t kGraphicSkeletonSlot = 0x78 / sizeof(void*);
    // The same getter that also marks the skeleton changed and keeps its posing and placing queued for 60 frames.
    constexpr size_t kGraphicSkeletonChangedSlot = 0x7C / sizeof(void*);

    // The graphic component's models and their count; in a model its scene helper, in that the geometry resource, whose
    // path hash is at +0x1C.
    constexpr ptrdiff_t kModels = 0x30;
    constexpr ptrdiff_t kModelCount = 0x34;
    constexpr ptrdiff_t kModelHelper = 0x34;
    constexpr ptrdiff_t kHelperGeometry = 0x10;
    constexpr ptrdiff_t kResourcePath = 0x1C;

    // CGraphicComponent::SetRenderInNearZ (mask, on; RET 8) and SetCastShadow (on; RET 4), by vtable slot.
    using SetNearFn = void(__fastcall*)(uint8_t* graphic, void* unused, uint32_t mask, bool on);
    using SetShadowFn = void(__fastcall*)(uint8_t* graphic, void* unused, bool on);
    constexpr size_t kSetRenderInNearSlot = 0x98 / sizeof(void*);
    constexpr size_t kSetCastShadowSlot = 0xA0 / sizeof(void*);
    // The graphic component's near-range viewport mask, and its flags, whose bit 2 is casting shadows.
    constexpr ptrdiff_t kNearViewports = 0x12C;
    constexpr ptrdiff_t kGraphicFlags = 0x3C;
    constexpr uint8_t kCastShadowBit = 4;

    // A skeleton's bones: their array and count, and in each the name, the local and model frames and the parent.
    constexpr ptrdiff_t kBones = 0x20;
    constexpr ptrdiff_t kBoneCount = 0x2C;
    constexpr ptrdiff_t kBoneSize = 0xA0;
    constexpr ptrdiff_t kBoneLocal = 0x10;
    constexpr ptrdiff_t kBoneModel = 0x50;
    constexpr ptrdiff_t kBoneParent = 0x90;
    constexpr ptrdiff_t kBoneHeld = 0x94;

    uint8_t* BoneAt(uint8_t* skeleton, int index) {
        return Field<uint8_t*>(skeleton, kBones) + index * kBoneSize;
    }
}

namespace Wristwatch::Entity {

bool Install() {
    if (!g_lock || !g_getComponent || !g_bind || !g_setMatrix || !g_setVisible) {
        FCSE::ApiPointer()->Log("entity: the engine's entity calls were not all found in this build");
        return false;
    }
    return true;
}

uint8_t* OfHandle(const void* handle) {
    return handle != nullptr ? Field<uint8_t*>(const_cast<uint8_t*>(static_cast<const uint8_t*>(handle)), kHandleEntity)
                             : nullptr;
}

uint8_t* Component(uint8_t* entity, uint32_t classId) {
    g_lock(entity, nullptr);
    return g_getComponent(entity, nullptr, &classId);
}

uint8_t* Skeleton(uint8_t* entity, bool changed) {
    uint8_t* graphic = Component(entity, kGraphicComponent);
    return graphic != nullptr
               ? Field<GraphicSkeletonFn*>(graphic, 0)[changed ? kGraphicSkeletonChangedSlot : kGraphicSkeletonSlot](graphic)
               : nullptr;
}

uint32_t ModelCount(uint8_t* entity) {
    uint8_t* graphic = Component(entity, kGraphicComponent);
    return graphic != nullptr ? Field<uint32_t>(graphic, kModelCount) : 0;
}

bool ModelPath(uint8_t* entity, uint32_t index, uint32_t& hash) {
    uint8_t* graphic = Component(entity, kGraphicComponent);
    if (graphic == nullptr || index >= Field<uint32_t>(graphic, kModelCount)) {
        return false;
    }
    uint8_t* model = Field<uint8_t**>(graphic, kModels)[index];
    uint8_t* helper = model != nullptr ? Field<uint8_t*>(model, kModelHelper) : nullptr;
    uint8_t* geometry = helper != nullptr ? Field<uint8_t*>(helper, kHelperGeometry) : nullptr;
    if (geometry == nullptr) {
        return false;
    }
    hash = Field<uint32_t>(geometry, kResourcePath);
    return true;
}

int BoneCount(uint8_t* skeleton) { return static_cast<int>(Field<uint32_t>(skeleton, kBoneCount)); }

uint32_t BoneName(uint8_t* skeleton, int bone) { return Field<uint32_t>(BoneAt(skeleton, bone), 0); }

int FindBone(uint8_t* skeleton, uint32_t name) {
    const int count = BoneCount(skeleton);
    for (int i = 0; i < count; ++i) {
        if (BoneName(skeleton, i) == name) {
            return i;
        }
    }
    return -1;
}

float* Local(uint8_t* skeleton, int bone) { return &Field<float>(BoneAt(skeleton, bone), kBoneLocal); }

float* Model(uint8_t* skeleton, int bone) { return &Field<float>(BoneAt(skeleton, bone), kBoneModel); }

int Parent(uint8_t* skeleton, int bone) { return Field<int>(BoneAt(skeleton, bone), kBoneParent); }

void Hold(uint8_t* skeleton, int bone) { Field<uint8_t>(BoneAt(skeleton, bone), kBoneHeld) = 1; }

void Bind(uint8_t* parent, uint8_t* handle, uint32_t bone) {
    ++Field<int32_t>(handle, kHandleCount);
    g_lock(parent, nullptr);
    g_bind(parent, nullptr, handle, &bone, 0, 0);
}

bool Bound(uint8_t* entity) {
    g_lock(entity, nullptr);
    return (Field<uint32_t>(entity, kEntityFlags) & kBound) != 0;
}

void SetFrame(uint8_t* entity, const float* frame) {
    g_lock(entity, nullptr);
    g_setMatrix(entity, nullptr, frame, nullptr);
}

void SetVisible(uint8_t* entity, bool visible) {
    g_lock(entity, nullptr);
    g_setVisible(entity, nullptr, visible);
}

std::span<uint8_t*> Children(uint8_t* entity) {
    namespace Binding = Dunia::CBindingComponent;
    g_lock(entity, nullptr);
    uint8_t* binding = Field<uint8_t*>(entity, Dunia::CEntity::kBinding);
    if (binding == nullptr) {
        return {};
    }
    return {Field<uint8_t**>(binding, Binding::kChildren), Field<uint32_t>(binding, Binding::kChildCount)};
}

void SetChildCount(uint8_t* entity, uint32_t count) {
    g_lock(entity, nullptr);
    Field<uint32_t>(Field<uint8_t*>(entity, Dunia::CEntity::kBinding), Dunia::CBindingComponent::kChildCount) = count;
}

bool Named(uint8_t* entity, const char* name) {
    g_lock(entity, nullptr);
    return std::strcmp(Dunia::CEntity::Name(entity).Text(), name) == 0;
}

void MirrorRender(uint8_t* source, uint8_t* target) {
    uint8_t* from = source != nullptr ? Component(source, kGraphicComponent) : nullptr;
    uint8_t* to = target != nullptr ? Component(target, kGraphicComponent) : nullptr;
    if (from == nullptr || to == nullptr) {
        return;
    }
    const uint32_t want = Field<uint32_t>(from, kNearViewports);
    const uint32_t have = Field<uint32_t>(to, kNearViewports);
    if (want != have) {
        // Takes the mask in or out of the near range, the second argument saying which.
        Field<SetNearFn*>(to, 0)[kSetRenderInNearSlot](to, nullptr, want != 0 ? want : have, want != 0);
    }
    const bool shadow = (Field<uint8_t>(from, kGraphicFlags) & kCastShadowBit) != 0;
    if (shadow != ((Field<uint8_t>(to, kGraphicFlags) & kCastShadowBit) != 0)) {
        Field<SetShadowFn*>(to, 0)[kSetCastShadowSlot](to, nullptr, shadow);
    }
}

}
