#include "engine.h"

#include "fcse_api.h"

#include <algorithm>

namespace MapOverhaul::Engine {

namespace {
    using LockFn = void(__fastcall*)(uint8_t* entity, void* unused);
    using GetComponentFn = uint8_t*(__fastcall*)(uint8_t* entity, void* unused, const uint32_t* classId);
    using GraphicSkeletonFn = uint8_t*(__fastcall*)(uint8_t* graphic);
    using BindFn = void(__fastcall*)(uint8_t* parent, void* unused, uint8_t* child, const uint32_t* bone, int zero,
                                     int no);
    using SetMatrixFn = void(__fastcall*)(uint8_t* entity, void* unused, const float* frame, void* component);
    using UnbindFn = void(__fastcall*)(uint8_t* parent, void* unused, uint32_t childLow, uint32_t childHigh);
    using SetVisibleFn = void(__fastcall*)(uint8_t* entity, void* unused, bool visible);
    using DescriptorFn = uint8_t*(__cdecl*)();
    using WorldNameFn = const char*(__fastcall*)(uint8_t* descriptor);
    using CategoryFn = const uint32_t*(__fastcall*)(void* equipment, void* unused);

    FCSE::Relocation<LockFn> g_lock{FCSE::Uplay(0x004DD4F0)};
    FCSE::Relocation<GetComponentFn> g_getComponent{FCSE::Uplay(0x004E2CC0)};
    // CEntity::Bind, which takes the child's handle by value and lets go of it, and does nothing to a child bound
    // already; and CEntity::Unbind, called on the parent with the child's id.
    FCSE::Relocation<BindFn> g_bind{FCSE::Uplay(0x004E11B0)};
    FCSE::Relocation<UnbindFn> g_unbind{FCSE::Uplay(0x004E01D0)};
    FCSE::Relocation<SetMatrixFn> g_setMatrix{FCSE::Uplay(0x004DF440)};
    // CEntity::SetIsVisible(bool).
    FCSE::Relocation<SetVisibleFn> g_setVisible{FCSE::Pattern(
        "53 8B 5C 24 08 33 C0 8A E3 56 8B F1 57 33 FF 33 46 70 25 00 01 00 00 31 46 70")};
    // CWorldDescriptor's instance, made on first use, and CWorldDescriptorImpl::GetName, the world it describes.
    FCSE::Relocation<DescriptorFn> g_descriptor{FCSE::Uplay(0x002A1480)};
    FCSE::Relocation<WorldNameFn> g_worldName{FCSE::Uplay(0x002A28C0)};

    constexpr ptrdiff_t kHandleEntity = 0x0C;
    // The equipment's category, the map's being "map".
    constexpr size_t kCategorySlot = 0x8C / sizeof(void*);
    constexpr uint32_t kMap = FCSE::Crc32("map");
    // An entity's id, its flags and its binding component; the flag it is bound by; and the binding's parent.
    constexpr ptrdiff_t kEntityId = 0x08;
    constexpr ptrdiff_t kEntityFlags = 0x70;
    constexpr ptrdiff_t kEntityBinding = 0x78;
    constexpr uint32_t kBound = 0x400;
    constexpr uint32_t kVisible = 0x100;
    constexpr ptrdiff_t kBindingParent = 0x18;
    constexpr size_t kGraphicSkeletonSlot = 0x78 / sizeof(void*);
    // The pawn's data and its body's graphic component.
    constexpr ptrdiff_t kPawnData = 0x10;
    constexpr ptrdiff_t kDataBodyGraphic = 0x0C;
}

void Enclose(uint8_t* skeleton) {
    float* box = &Field<float>(skeleton, 0);
    const uint32_t count = BoneCount(skeleton);
    for (uint32_t i = 0; i < count; ++i) {
        const float* place = Model(skeleton, i) + 12;
        for (int k = 0; k < 3; ++k) {
            box[k] = i == 0 ? place[k] : std::min(box[k], place[k]);
            box[3 + k] = i == 0 ? place[k] : std::max(box[3 + k], place[k]);
        }
    }
}

int FindBone(uint8_t* skeleton, uint32_t name) {
    const uint32_t count = BoneCount(skeleton);
    for (uint32_t i = 0; i < count; ++i) {
        if (BoneName(skeleton, i) == name) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

uint8_t* SkeletonOf(uint8_t* graphic) {
    return Field<GraphicSkeletonFn*>(graphic, 0)[kGraphicSkeletonSlot](graphic);
}

uint8_t* SkeletonOfEntity(uint8_t* entity) {
    uint8_t* graphic = entity != nullptr ? ComponentOf(entity, kGraphicComponent) : nullptr;
    return graphic != nullptr ? SkeletonOf(graphic) : nullptr;
}

uint8_t* BodySkeleton(uint8_t* pawn) {
    uint8_t* graphic = Field<uint8_t*>(Field<uint8_t*>(pawn, kPawnData), kDataBodyGraphic);
    return graphic != nullptr ? SkeletonOf(graphic) : nullptr;
}

uint8_t* EntityOf(const void* handle) {
    return handle != nullptr ? Field<uint8_t*>(handle, kHandleEntity) : nullptr;
}

uint8_t* ComponentOf(uint8_t* entity, uint32_t classId) {
    g_lock(entity, nullptr);
    return g_getComponent(entity, nullptr, &classId);
}

uint8_t* GadgetEntity(const void* strategy) {
    return EntityOf(Field<uint8_t*>(Field<uint8_t*>(strategy, kStrategyEquipment), kEquipmentEntity));
}

bool IsMap(const void* strategy) {
    void* equipment = Field<void*>(strategy, kStrategyEquipment);
    return equipment != nullptr && *Field<CategoryFn*>(equipment, 0)[kCategorySlot](equipment, nullptr) == kMap;
}

void Bind(uint8_t* parent, uint8_t* handle, uint32_t bone) {
    ++Field<int32_t>(handle, kHandleCount);
    g_lock(parent, nullptr);
    g_bind(parent, nullptr, handle, &bone, 0, 0);
}

void SetFrame(uint8_t* entity, const float* frame) {
    g_lock(entity, nullptr);
    g_setMatrix(entity, nullptr, frame, nullptr);
}

uint8_t* ParentOf(uint8_t* entity) {
    g_lock(entity, nullptr);
    if ((Field<uint32_t>(entity, kEntityFlags) & kBound) == 0) {
        return nullptr;
    }
    uint8_t* binding = Field<uint8_t*>(entity, kEntityBinding);
    return binding != nullptr ? EntityOf(Field<uint8_t*>(binding, kBindingParent)) : nullptr;
}

void Unbind(uint8_t* entity) {
    uint8_t* parent = ParentOf(entity);
    if (parent != nullptr) {
        g_lock(parent, nullptr);
        g_unbind(parent, nullptr, Field<uint32_t>(entity, kEntityId), Field<uint32_t>(entity, kEntityId + 4));
    }
}

void SetVisible(uint8_t* entity, bool visible) {
    g_lock(entity, nullptr);
    g_setVisible(entity, nullptr, visible);
}

bool Visible(uint8_t* entity) {
    g_lock(entity, nullptr);
    return (Field<uint32_t>(entity, kEntityFlags) & kVisible) != 0;
}

bool Found() {
    return g_lock && g_getComponent && g_bind && g_unbind && g_setMatrix && g_setVisible;
}

const char* WorldName() {
    return WorldNameFound() ? g_worldName(g_descriptor()) : nullptr;
}

bool WorldNameFound() {
    return g_descriptor && g_worldName;
}

}
