// Entities by id, and the local player's body and look. The holder layout and the look fields are
// DevTools' (src/engine/entity.cpp, player.cpp); see docs/docs/engine-internals/first-person-aiming.md.
#include "engine/world.h"

#include "engine/memory.h"
#include "fcse_api.h"

#include <cmath>

namespace {
    using RefFromIdFn = void*(__fastcall*)(void* refWorld, void* unused, void** out, uint32_t idLow,
                                           uint32_t idHigh);
    using ReleaseRefFn = void(__fastcall*)(void* ref);
    using FreeRefFn = void(__cdecl*)(void* ref);
    using GetLocalPlayerFn = void*(__cdecl*)();
    using PawnClassFn = const uint8_t*(__cdecl*)();
    using GetComponentFn = void*(__fastcall*)(void* entity, void* unused, const void* tag);

    // The camera manager's resolve-and-set-focus sequence, which holds the ref world and the call
    // that turns an id into a holder; and the ghost camera's activate handler, which fetches a
    // component by its class tag.
    FCSE::Relocation<uint8_t*> g_focusResolve{FCSE::Pattern(
        "8B 55 0C 8B 45 08 52 50 8D 4C 24 4C 51 8B 0D ?? ?? ?? ?? E8 ?? ?? ?? ?? 8B 7C 24 44 83 7F "
        "0C 00 74 12 51 8B C4 89 38 83 47 08 01 8B 13 8B 42 78 8B CB FF D0")};
    FCSE::Relocation<uint8_t*> g_componentSite{FCSE::Pattern(
        "83 3D ?? ?? ?? ?? 00 75 07 33 C9 E8 ?? ?? ?? ?? 68 ?? ?? ?? ?? 8B CE E8 ?? ?? ?? ?? 85 ED "
        "8B F8 75 0D 85 FF 75 09")};
    FCSE::Relocation<ReleaseRefFn> g_releaseRef{FCSE::Uplay(0x0029B7F0)};
    FCSE::Relocation<FreeRefFn> g_freeRef{FCSE::Uplay(0x00228AD0)};
    FCSE::Relocation<GetLocalPlayerFn> g_getLocalPlayer{FCSE::Uplay(0x00831870)};
    FCSE::Relocation<PawnClassFn> g_pawnClass{FCSE::Uplay(0x00040A80)};

    constexpr size_t kRefWorldGlobal = 0x0F;
    constexpr size_t kRefFromIdCall = 0x13;
    constexpr size_t kGetComponentCall = 0x17;

    constexpr ptrdiff_t kRefCount = 0x08;
    constexpr ptrdiff_t kRefEntity = 0x0C;
    constexpr ptrdiff_t kEntityMatrix = 0x30;
    constexpr ptrdiff_t kPlayerScene = 0x04;
    constexpr ptrdiff_t kHierarchyPawnId = 0x14;

    // The pawn's data, in it the desired and the effective look, and in each the pitch and the yaw,
    // in radians and each kept twice.
    constexpr ptrdiff_t kPawnData = 0x10;
    constexpr ptrdiff_t kLooks[] = {0x140, 0x2D0};
    constexpr ptrdiff_t kLookPitches[] = {0x38, 0x44};
    constexpr ptrdiff_t kLookYaws[] = {0x40, 0x4C};

    constexpr float kRadiansPerDegree = 0.0174532925f;
    constexpr float kQuarterTurn = 1.57079633f;

    void*** g_refWorld = nullptr;
    RefFromIdFn g_refFromId = nullptr;
    GetComponentFn g_getComponent = nullptr;

    template <typename T>
    T CallTarget(uint8_t* site) {
        return reinterpret_cast<T>(site + 5 + *reinterpret_cast<int32_t*>(site + 1));
    }

    const float* Matrix(void* entity) {
        return reinterpret_cast<const float*>(static_cast<uint8_t*>(entity) + kEntityMatrix);
    }

    uint8_t* PawnData() {
        void* pawn = DialogSystem::World::PlayerPawn();
        return pawn != nullptr ? DialogSystem::Read<uint8_t*>(pawn, kPawnData) : nullptr;
    }
}

namespace DialogSystem::World {

bool Install() {
    if (!g_focusResolve || !g_componentSite || !g_releaseRef || !g_freeRef || !g_getLocalPlayer ||
        !g_pawnClass) {
        FCSE::ApiPointer()->Log("world: entities or the player were not found in this build");
        return false;
    }
    g_refWorld = *reinterpret_cast<void****>(g_focusResolve.get() + kRefWorldGlobal);
    g_refFromId = CallTarget<RefFromIdFn>(g_focusResolve.get() + kRefFromIdCall);
    g_getComponent = CallTarget<GetComponentFn>(g_componentSite.get() + kGetComponentCall);
    return true;
}

void* Acquire(uint64_t id) {
    if (id == 0 || id == UINT64_MAX || g_refWorld == nullptr || *g_refWorld == nullptr) {
        return nullptr;
    }
    void* ref = nullptr;
    g_refFromId(*g_refWorld, nullptr, &ref, static_cast<uint32_t>(id), static_cast<uint32_t>(id >> 32));
    return ref;
}

void Release(void*& ref) {
    if (ref == nullptr) {
        return;
    }
    auto* count = reinterpret_cast<int32_t*>(static_cast<uint8_t*>(ref) + kRefCount);
    if (--*count == 0) {
        g_releaseRef.get()(ref);
        g_freeRef.get()(ref);
    }
    ref = nullptr;
}

void* Of(void* ref) { return ref != nullptr ? Read<void*>(ref, kRefEntity) : nullptr; }

Vec3 Position(void* entity) {
    const float* matrix = Matrix(entity);
    return {matrix[12], matrix[13], matrix[14]};
}

void* PlayerEntity() {
    void* local = g_getLocalPlayer.get()();
    return local != nullptr ? FCSE::ApiPointer()->EntityData->EntityOf(Read<void*>(local, kPlayerScene))
                            : nullptr;
}

void* PlayerPawn() {
    void* entity = PlayerEntity();
    return entity != nullptr ? g_getComponent(entity, nullptr, g_pawnClass.get()() + kHierarchyPawnId)
                             : nullptr;
}

bool Look(float* yaw, float* pitch) {
    void* entity = PlayerEntity();
    uint8_t* data = PawnData();
    if (entity == nullptr || data == nullptr) {
        return false;
    }
    const float* matrix = Matrix(entity);
    *yaw = (std::atan2(matrix[5], matrix[4]) - kQuarterTurn) / kRadiansPerDegree;
    *pitch = Read<float>(data, kLooks[1] + kLookPitches[0]) / kRadiansPerDegree;
    return true;
}

bool SetLook(float yaw, float pitch) {
    float bodyYaw = 0.0f;
    float bodyPitch = 0.0f;
    uint8_t* data = PawnData();
    if (data == nullptr || !Look(&bodyYaw, &bodyPitch)) {
        return false;
    }
    // The look's yaw is turned by its difference to the body's, which it is not measured against.
    const float turn = std::remainder(yaw - bodyYaw, 360.0f) * kRadiansPerDegree;
    for (const ptrdiff_t look : kLooks) {
        for (int copy = 0; copy < 2; ++copy) {
            *reinterpret_cast<float*>(data + look + kLookYaws[copy]) += turn;
            *reinterpret_cast<float*>(data + look + kLookPitches[copy]) = pitch * kRadiansPerDegree;
        }
    }
    return true;
}

}
