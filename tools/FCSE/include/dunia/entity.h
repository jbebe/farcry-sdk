// Entities: the entity, its components, the counted proxies to it, the entity system, classes.
#pragma once

#include <cstddef>
#include <cstdint>

#include "dunia/memory.h"
#include "fcse_api.h"

namespace Dunia::CMemMng {

using NFreeFn = void(__cdecl*)(void* memory);
inline FCSE::Relocation<NFreeFn> NFree{FCSE::Uplay(0x00228AD0)};

}

namespace Dunia::CDynamicType {

// The vtable slot of every engine object that returns its class hierarchy.
inline constexpr size_t kGetClassHierarchyInfoSlot = 1;

// In a class hierarchy: how many classes it holds, and from there their ids, base class first.
inline constexpr ptrdiff_t kDepth = 0x04;
inline constexpr ptrdiff_t kIds = 0x08;

using GetClassHierarchyInfoFn = const uint8_t*(__fastcall*)(const void* object);

// The class hierarchy of `object`.
inline const uint8_t* Hierarchy(const void* object) {
    return Slot<GetClassHierarchyInfoFn>(object, kGetClassHierarchyInfoSlot)(object);
}

inline uint32_t Depth(const uint8_t* hierarchy) {
    return Field<uint32_t>(hierarchy, kDepth);
}

// The id of the class at `index` in the hierarchy.
inline uint32_t Id(const uint8_t* hierarchy, uint32_t index) {
    return Field<uint32_t>(hierarchy, kIds + static_cast<ptrdiff_t>(index) * 4);
}

}

namespace Dunia::CEntityProxy {

// How many holders the proxy has, and the entity it counts a reference to.
inline constexpr ptrdiff_t kReferences = 0x08;
inline constexpr ptrdiff_t kEntity = 0x0C;

using DestructFn = void(__fastcall*)(void* proxy);
inline FCSE::Relocation<DestructFn> Destruct{FCSE::Uplay(0x0029B7F0)};

// The entity a proxy holds, or null.
inline uint8_t* EntityOf(const void* proxy) {
    return proxy != nullptr ? Field<uint8_t*>(proxy, kEntity) : nullptr;
}

// Takes one more reference.
inline void IncRef(void* proxy) {
    ++Field<int32_t>(proxy, kReferences);
}

// Lets go of one reference, destroying and freeing the proxy when it was the last.
inline void DecRef(void* proxy) {
    if (proxy != nullptr && --Field<int32_t>(proxy, kReferences) == 0) {
        Destruct(proxy);
        CMemMng::NFree(proxy);
    }
}

}

namespace Dunia::CEntitySystem {

using SpawnEntityFromArchetypeFn = void(__fastcall*)(void* system, void* unused, void** out,
                                                     const EngineString<char>* archetype,
                                                     const uint32_t* layer);
inline FCSE::Relocation<SpawnEntityFromArchetypeFn> SpawnEntityFromArchetype{
    FCSE::Uplay(0x004EAA80)};

using RemoveGenericEntityFn = void(__fastcall*)(void* system, void* unused, uint32_t idLow,
                                                uint32_t idHigh);
inline FCSE::Relocation<RemoveGenericEntityFn> RemoveGenericEntity{FCSE::Uplay(0x004EA390)};

// Writes the counted proxy of the entity with the id to `out`, a proxy holding no entity when there
// is none.
using RefFromIdFn = void(__fastcall*)(void* system, void* unused, void** out, uint32_t idLow,
                                      uint32_t idHigh);
inline FCSE::Relocation<RefFromIdFn> RefFromId{FCSE::Uplay(0x00055820)};

// Where the game keeps its one entity system.
inline FCSE::Relocation<void**> InstancePointer{FCSE::Uplay(0x01644E80)};

// The entity system, or null.
inline void* Instance() {
    return InstancePointer ? *InstancePointer.get() : nullptr;
}

// The counted proxy of the entity with the full 64-bit `id`, to DecRef; null when there is no
// entity system.
inline void* ProxyOf(uint64_t id) {
    void* system = Instance();
    if (system == nullptr || !RefFromId) {
        return nullptr;
    }
    void* proxy = nullptr;
    RefFromId(system, nullptr, &proxy, static_cast<uint32_t>(id), static_cast<uint32_t>(id >> 32));
    return proxy;
}

}

namespace Dunia::CEntity {

inline constexpr ptrdiff_t kId = 0x08;
inline constexpr ptrdiff_t kName = 0x10;
// The 4x4 world matrix, a Matrix44.
inline constexpr ptrdiff_t kMatrix = 0x30;
// Where the entity stands, the place row of its matrix.
inline constexpr ptrdiff_t kPlace = 0x60;
inline constexpr ptrdiff_t kFlags = 0x70;
inline constexpr uint32_t kVisible = 0x100;
inline constexpr uint32_t kBound = 0x400;
// The CBindingComponent.
inline constexpr ptrdiff_t kBinding = 0x78;

// Waits for the entity's pending job; the engine runs it before reading or changing an entity.
using LockFn = void(__fastcall*)(void* entity);
inline FCSE::Relocation<LockFn> Lock{FCSE::Uplay(0x004DD4F0)};

using GetComponentFn = uint8_t*(__fastcall*)(void* entity, void* unused, const uint32_t* classId);
inline FCSE::Relocation<GetComponentFn> GetComponent{FCSE::Uplay(0x004E2CC0)};

using SetPosFn = void(__fastcall*)(void* entity, void* unused, float x, float y, float z);
inline FCSE::Relocation<SetPosFn> SetPos{FCSE::Uplay(0x004E01B0)};

// The three angles of the engine's ndAngle3, in its order.
using SetAnglesFn = void(__fastcall*)(void* entity, void* unused, float angle0, float angle1,
                                      float angle2);
inline FCSE::Relocation<SetAnglesFn> SetAngles{FCSE::Uplay(0x004E01C0)};

using SetMatrixFn = void(__fastcall*)(void* entity, void* unused, const Matrix44* matrix,
                                      void* component);
inline FCSE::Relocation<SetMatrixFn> SetMatrix{FCSE::Uplay(0x004DF440)};

// Binds the child, whose proxy is passed by value and released by the call, under the entity at the
// bone.
using BindFn = void(__fastcall*)(void* entity, void* unused, void* childProxy, const uint32_t* bone,
                                 uint32_t unknown, bool flag);
inline FCSE::Relocation<BindFn> Bind{FCSE::Uplay(0x004E11B0)};

using SetIsVisibleFn = void(__fastcall*)(void* entity, void* unused, bool visible);
inline FCSE::Relocation<SetIsVisibleFn> SetIsVisible{FCSE::Uplay(0x004DDB20)};

// The full 64-bit id.
inline uint64_t Id(const void* entity) {
    return Field<uint64_t>(entity, kId);
}

inline Matrix44& Matrix(const void* entity) {
    return Field<Matrix44>(entity, kMatrix);
}

inline Vec3& Place(const void* entity) {
    return Field<Vec3>(entity, kPlace);
}

// The entity's name; lock the entity first.
inline const EngineString<char>& Name(const void* entity) {
    return Field<EngineString<char>>(entity, kName);
}

// The entity's component of the class `classId` (a hash of its name), the entity locked first; null
// when it has none or the calls are not mapped.
inline uint8_t* Component(void* entity, uint32_t classId) {
    if (entity == nullptr || !Lock || !GetComponent) {
        return nullptr;
    }
    Lock(entity);
    return GetComponent(entity, nullptr, &classId);
}

}

namespace Dunia::CEntityComponent {

// The proxy of the component's entity.
inline constexpr ptrdiff_t kEntityProxy = 0x08;

// The entity of `component`, or null.
inline uint8_t* EntityOf(const void* component) {
    return component != nullptr ? CEntityProxy::EntityOf(Field<void*>(component, kEntityProxy))
                                : nullptr;
}

}

namespace Dunia::CBindingComponent {

// The proxy of the entity this one is bound under.
inline constexpr ptrdiff_t kParent = 0x18;
// The proxies of the entities bound under this one, and how many.
inline constexpr ptrdiff_t kChildren = 0x2C;
inline constexpr ptrdiff_t kChildCount = 0x30;

}

namespace Dunia::CGraphicComponent {

inline constexpr uint32_t kClassId = FCSE::Crc32("CGraphicComponent");

// The models array and how many it holds.
inline constexpr ptrdiff_t kModels = 0x30;
inline constexpr ptrdiff_t kModelCount = 0x34;
// A flag byte whose bit 4 is casting shadows.
inline constexpr ptrdiff_t kRenderFlags = 0x3C;
inline constexpr uint8_t kCastShadowBit = 4;
// A flag byte whose bit 4 is having position fractions.
inline constexpr ptrdiff_t kPlacementFlags = 0x3D;
inline constexpr uint8_t kHasFractionsBit = 4;
// The mask of viewports that render the component in the near range.
inline constexpr ptrdiff_t kRenderInNearZMask = 0x12C;

// Return the skeleton; the second also queues its posing and placing for the next frames.
inline constexpr size_t kGetSkeletonSlot = 0x78 / sizeof(void*);
inline constexpr size_t kGetSkeletonMarkingChangedSlot = 0x7C / sizeof(void*);
using GetSkeletonFn = uint8_t*(__fastcall*)(void* graphic);

}
