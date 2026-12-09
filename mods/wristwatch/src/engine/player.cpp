// The local player, its pawn and what the pawn is doing.
#include "engine/player.h"

#include "engine/entity.h"
#include "engine/memory.h"
#include "fcse_api.h"

#include <algorithm>

namespace {
    using Wristwatch::Field;

    using LocalPlayerFn = uint8_t*(__cdecl*)();
    using ClassFn = const uint8_t*(__cdecl*)();
    using CurrentVehicleFn = void*(__cdecl*)(uint8_t* pawn);
    using StateDriverFn = uint8_t*(__fastcall*)(uint8_t* pawn);
    using SignalFn = void(__fastcall*)(uint8_t* driver, void* unused, uint32_t signal);

    FCSE::Relocation<LocalPlayerFn> g_localPlayer{FCSE::Uplay(0x00831870)};
    // CPawn's class hierarchy, whose fourth class id is CPawn's own.
    FCSE::Relocation<ClassFn> g_pawnClass{FCSE::Uplay(0x00040A80)};
    FCSE::Relocation<CurrentVehicleFn> g_currentVehicle{FCSE::Uplay(0x000E7330)};
    // CGOStateMachineDriver::Signal, on the driver CPawn::GetStateDriver gives at its vtable's +0x78.
    FCSE::Relocation<SignalFn> g_signal{FCSE::Uplay(0x0029DA10)};

    constexpr size_t kPawnClass = 3;
    constexpr ptrdiff_t kHierarchyIds = 0x08;
    constexpr size_t kStateDriverSlot = 0x78 / sizeof(void*);
    constexpr uint32_t kCounters = FCSE::Crc32("CFCXCountersComponent");

    // The terminal's player, the player's and the pawn's handle of their entity, the pawn's data and in it the
    // inventory view, and the camera manager inside the terminal's scene with its cutscene byte.
    constexpr ptrdiff_t kTerminalPlayer = 0x04;
    constexpr ptrdiff_t kHandle = 0x08;
    constexpr ptrdiff_t kEntityPosition = 0x60;
    constexpr ptrdiff_t kPawnData = 0x10;
    constexpr ptrdiff_t kDataInventoryView = 0x4F0;
    // The pawn's effective stance in its data, and the stance swimming forces.
    constexpr ptrdiff_t kDataEffectiveStance = 0x374;
    constexpr int32_t kSwimmingStance = 2;
    constexpr ptrdiff_t kSceneCameraManager = 0xB8;
    constexpr ptrdiff_t kManagerLocked = 0x14;
    // The counters' health, a counter of what is left and what there can be at most.
    constexpr ptrdiff_t kHealth = 0x44;
    constexpr ptrdiff_t kCounterLeft = 0x10;
}

namespace Wristwatch::Player {

bool Install() {
    if (!g_localPlayer) {
        FCSE::ApiPointer()->Log("player: the local player accessor was not found in this build");
        return false;
    }
    if (!g_pawnClass || !g_currentVehicle || !g_signal || !Entity::Install()) {
        FCSE::ApiPointer()->Log("player: the pawn's class, vehicle or state machine calls were not found in this build");
        return false;
    }
    return true;
}

void* Local() { return g_localPlayer(); }

uint8_t* Pawn() {
    uint8_t* terminal = g_localPlayer();
    uint8_t* player = terminal != nullptr ? Field<uint8_t*>(terminal, kTerminalPlayer) : nullptr;
    uint8_t* entity = player != nullptr ? Entity::OfHandle(Field<uint8_t*>(player, kHandle)) : nullptr;
    if (entity == nullptr) {
        return nullptr;
    }
    const uint32_t pawn = *reinterpret_cast<const uint32_t*>(g_pawnClass() + kHierarchyIds + kPawnClass * sizeof(uint32_t));
    return Entity::Component(entity, pawn);
}

uint8_t* PawnEntity(uint8_t* pawn) { return Entity::OfHandle(Field<uint8_t*>(pawn, kHandle)); }

bool Position(uint8_t* pawn, float out[3]) {
    uint8_t* entity = PawnEntity(pawn);
    if (entity == nullptr) {
        return false;
    }
    std::copy_n(Vec3(entity, kEntityPosition), 3, out);
    return true;
}

bool Alive(uint8_t* pawn) {
    uint8_t* entity = PawnEntity(pawn);
    uint8_t* counters = entity != nullptr ? Entity::Component(entity, kCounters) : nullptr;
    uint8_t* health = counters != nullptr ? Field<uint8_t*>(counters, kHealth) : nullptr;
    return health != nullptr && Field<float>(health, kCounterLeft) > 0.0f;
}

bool InVehicle(uint8_t* pawn) { return g_currentVehicle(pawn) != nullptr; }

bool Swimming(uint8_t* pawn) {
    uint8_t* data = Field<uint8_t*>(pawn, kPawnData);
    return data != nullptr && Field<int32_t>(data, kDataEffectiveStance) == kSwimmingStance;
}

bool CameraLocked() {
    uint8_t* terminal = g_localPlayer();
    uint8_t* scene = terminal != nullptr ? Field<uint8_t*>(terminal, kTerminalPlayer) : nullptr;
    return scene != nullptr && Field<uint8_t>(scene + kSceneCameraManager, kManagerLocked) != 0;
}

uint8_t* InventoryView(uint8_t* pawn) { return Field<uint8_t*>(pawn, kPawnData) + kDataInventoryView; }

void Signal(uint8_t* pawn, uint32_t signal) {
    uint8_t* driver = Field<StateDriverFn*>(pawn, 0)[kStateDriverSlot](pawn);
    if (driver != nullptr) {
        g_signal(driver, nullptr, signal);
    }
}

}
