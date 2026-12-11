#include "engine/entity.h"

#include "engine/memory.h"
#include "fcse_api.h"

namespace {
    using RefFromIdFn = void*(__fastcall*)(void* refWorld, void* unused, void** out, uint32_t idLow,
                                           uint32_t idHigh);
    using DestroyHolderFn = void(__fastcall*)(void* holder);
    using FreeFn = void(__cdecl*)(void* memory);
    using LockFn = void(__fastcall*)(void* entity);
    using GetComponentFn = void*(__fastcall*)(void* entity, void* unused, const uint32_t* classId);
    using SpawnFn = void(__fastcall*)(void* system, void* unused, void** out, const OutpostOverhaul::EngineString* name,
                                      const uint32_t* layer);
    using SetPosFn = void(__fastcall*)(void* entity, void* unused, float x, float y, float z);
    using SetOrientationFn = void(__fastcall*)(void* entity, void* unused, const void* rotation, int32_t zero);
    using RemoveFn = void(__fastcall*)(void* system, void* unused, uint32_t idLow, uint32_t idHigh);
    using CurrentVehicleFn = void*(__cdecl*)(void* pawn);
    using PawnClassFn = const uint8_t*(__cdecl*)();

    // The camera manager's resolve-and-set-focus sequence: the ref world global, and the call that
    // turns an id into a holder.
    FCSE::Relocation<uint8_t*> g_focusResolve{FCSE::Pattern(
        "8B 55 0C 8B 45 08 52 50 8D 4C 24 4C 51 8B 0D ?? ?? ?? ?? E8 ?? ?? ?? ?? 8B 7C 24 44 83 7F "
        "0C 00 74 12 51 8B C4 89 38 83 47 08 01 8B 13 8B 42 78 8B CB FF D0")};
    constexpr ptrdiff_t kRefWorldGlobal = 0x0F;
    constexpr ptrdiff_t kRefFromIdCall = 0x13;

    // The holder's destructor and the engine's free, which the engine calls in a row on a last
    // reference; CEntity::Lock, which the engine calls before every component fetch; GetComponent.
    FCSE::Relocation<DestroyHolderFn> g_destroyHolder{FCSE::Uplay(0x0029B7F0)};
    FCSE::Relocation<FreeFn> g_free{FCSE::Uplay(0x00228AD0)};
    FCSE::Relocation<LockFn> g_lock{FCSE::Uplay(0x004DD4F0)};
    FCSE::Relocation<GetComponentFn> g_getComponent{FCSE::Uplay(0x004E2CC0)};

    // CEntitySystem's instance, its SpawnEntityFromArchetype and RemoveGenericEntity (RET 0xC, RET 8),
    // and CEntity's SetPos and SetOrientation (RET 0xC, RET 8).
    FCSE::Relocation<void* const*> g_entitySystem{FCSE::Uplay(0x01644E80)};
    FCSE::Relocation<SpawnFn> g_spawn{FCSE::Uplay(0x004EAA80)};
    FCSE::Relocation<RemoveFn> g_remove{FCSE::Uplay(0x004EA390)};
    FCSE::Relocation<SetPosFn> g_setPos{FCSE::Uplay(0x004E01B0)};
    FCSE::Relocation<SetOrientationFn> g_setOrientation{FCSE::Uplay(0x004DF660)};
    // CPawn::GetCurrentVehicle: the vehicle a pawn component sits in, or null; and CPawn's class hierarchy,
    // where the pawn component's class id sits.
    FCSE::Relocation<CurrentVehicleFn> g_currentVehicle{FCSE::Uplay(0x000E7330)};
    FCSE::Relocation<PawnClassFn> g_pawnClass{FCSE::Uplay(0x00040A80)};
    constexpr ptrdiff_t kHierarchyPawnId = 0x14;

    constexpr ptrdiff_t kHolderReferences = 0x08;
    constexpr ptrdiff_t kHolderEntity = 0x0C;
    constexpr ptrdiff_t kEntityId = 0x08;
    constexpr ptrdiff_t kEntityPosition = 0x60;

    // CFCXCountersComponent's class id, its health CCounter, and in it the value.
    constexpr uint32_t kCountersClass = FCSE::Crc32("CFCXCountersComponent");
    constexpr ptrdiff_t kCountersHealth = 0x44;
    constexpr ptrdiff_t kCounterValue = 0x10;

    void* const* g_refWorld = nullptr;
    RefFromIdFn g_refFromId = nullptr;
}

namespace OutpostOverhaul::Entity {

bool Install() {
    if (g_focusResolve) {
        uint8_t* site = g_focusResolve.get();
        g_refWorld = Read<void* const*>(site, kRefWorldGlobal);
        g_refFromId = reinterpret_cast<RefFromIdFn>(site + kRefFromIdCall + 5 +
                                                    Read<int32_t>(site, kRefFromIdCall + 1));
    }
    if (g_refFromId == nullptr || !g_destroyHolder || !g_free || !g_lock || !g_getComponent || !g_entitySystem ||
        !g_spawn || !g_remove || !g_setPos || !g_setOrientation || !g_currentVehicle || !g_pawnClass) {
        FCSE::ApiPointer()->Log("entity: what reaches, spawns or places an entity was not found in this build");
        return false;
    }
    return true;
}

void* Acquire(uint64_t id) {
    if (*g_refWorld == nullptr) {
        return nullptr;
    }
    void* holder = nullptr;
    g_refFromId(*g_refWorld, nullptr, &holder, static_cast<uint32_t>(id), static_cast<uint32_t>(id >> 32));
    return holder;
}

void AddRef(void* holder) { Field<int32_t>(holder, kHolderReferences) += 1; }

void Release(void*& holder) {
    if (holder == nullptr) {
        return;
    }
    if (--Field<int32_t>(holder, kHolderReferences) == 0) {
        g_destroyHolder(holder);
        g_free(holder);
    }
    holder = nullptr;
}

void* Of(const void* holder) { return holder != nullptr ? Read<void*>(holder, kHolderEntity) : nullptr; }

uint64_t Id(const void* entity) { return Read<uint64_t>(entity, kEntityId); }

const float* Where(const void* entity) {
    return reinterpret_cast<const float*>(static_cast<const uint8_t*>(entity) + kEntityPosition);
}

void Position(const void* entity, float& x, float& y) {
    x = Where(entity)[0];
    y = Where(entity)[1];
}

void* Component(void* entity, uint32_t classId) {
    g_lock(entity);
    return g_getComponent(entity, nullptr, &classId);
}

bool InVehicle(void* entity) {
    void* pawn = Component(entity, Read<uint32_t>(g_pawnClass(), kHierarchyPawnId));
    return pawn != nullptr && g_currentVehicle(pawn) != nullptr;
}

std::optional<float> Health(void* entity) {
    const void* counters = Component(entity, kCountersClass);
    const void* counter = counters != nullptr ? Read<const void*>(counters, kCountersHealth) : nullptr;
    if (counter == nullptr) {
        return std::nullopt;
    }
    return Read<float>(counter, kCounterValue);
}

void* Spawn(const char* name, const uint32_t* layer) {
    const EngineString archetype = EngineString::Of(name);
    void* holder = nullptr;
    g_spawn(*g_entitySystem.get(), nullptr, &holder, &archetype, layer);
    if (Of(holder) == nullptr) {
        Release(holder);
    }
    return holder;
}

void Place(void* entity, float x, float y, float z, const void* rotation) {
    g_lock(entity);
    g_setPos(entity, nullptr, x, y, z);
    g_lock(entity);
    g_setOrientation(entity, nullptr, rotation, 0);
}

void Remove(uint64_t id) {
    g_remove(*g_entitySystem.get(), nullptr, static_cast<uint32_t>(id), static_cast<uint32_t>(id >> 32));
}

}
