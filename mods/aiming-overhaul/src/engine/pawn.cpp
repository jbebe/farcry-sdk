// The player's pawn. See docs/docs/engine-internals/first-person-aiming.md#holding-the-breath.
#include "engine/pawn.h"

#include "fcse_api.h"

#include <algorithm>
#include <cmath>

namespace {
    using AimingOverhaul::Field;

    constexpr uint32_t kCounters = FCSE::Crc32("CFCXCountersComponentPlayer");
    constexpr uint32_t kShaker = FCSE::Crc32("CCameraShakeAndPadRumbleComponent");

    // A pawn's entity proxy; the counters' health and stamina, each a counter of what is left and
    // the most there can be; and the camera shake's three angles.
    constexpr ptrdiff_t kPawnProxy = 0x08;
    constexpr ptrdiff_t kHealth = 0x44;
    constexpr ptrdiff_t kStamina = 0x64;
    constexpr ptrdiff_t kCounterLeft = 0x10;
    constexpr ptrdiff_t kCounterMost = 0x14;
    constexpr ptrdiff_t kShake = 0x128;
    // An entity's 4x4 in the world: three axes, then its place.
    constexpr ptrdiff_t kEntityPlace = 0x60;
    constexpr ptrdiff_t kEntityAxes = 0x30;

    // CVehicle::GetCurrentVehicle(pawn), and CInventoryViewPawn::GetEquippedGadget on the inventory.
    using CurrentVehicleFn = void*(__cdecl*)(uint8_t* pawn);
    using EquippedGadgetFn = void*(__fastcall*)(uint8_t* inventory);
    FCSE::Relocation<CurrentVehicleFn> g_currentVehicle{FCSE::Uplay(0x000E7330)};
    FCSE::Relocation<EquippedGadgetFn> g_equippedGadget{FCSE::Uplay(0x00129E20)};

    // CPawn::GetStateDriver, the vtable's +0x78; and CGOStateMachineDriver::BelongsToGroup(&group),
    // __thiscall, RET 4, the group the Crc32 of its full name.
    constexpr size_t kStateDriverSlot = 0x78 / sizeof(void*);
    using StateDriverFn = uint8_t*(__fastcall*)(uint8_t* pawn);
    using BelongsFn = bool(__fastcall*)(uint8_t* driver, void* unused, const uint32_t* group);
    FCSE::Relocation<BelongsFn> g_belongs{FCSE::Uplay(0x0029DBA0)};
    // The syringe and the critical heals.
    constexpr uint32_t kHealingGroup = FCSE::Crc32("::Healing/Healing/HealingGroup");
    // Idle and reloading; whatever may come up to the sights, firing among it; and a switch of guns.
    constexpr uint32_t kGunGroups[] = {
        FCSE::Crc32("::Interactions/InteractionsIdleGroup"),
        FCSE::Crc32("::Pawn Weapons/Weapon Mechanics/States/AllowIronSight"),
        FCSE::Crc32("::Pawn Weapons/Weapon Mechanics/States/SwitchingWeapon"),
    };

    // The pawn's state driver, where its groups can be asked, or null.
    uint8_t* Driver(uint8_t* pawn) {
        return g_belongs ? Field<StateDriverFn*>(pawn, 0)[kStateDriverSlot](pawn) : nullptr;
    }

    // The pawn's entity, or null.
    uint8_t* Entity(uint8_t* pawn) {
        return AimingOverhaul::ProxyEntity(Field<uint8_t*>(pawn, kPawnProxy));
    }

    // The pawn entity's component of the class named by `id`, or null.
    uint8_t* PawnComponent(uint8_t* pawn, uint32_t id) {
        uint8_t* entity = Entity(pawn);
        return entity != nullptr ? AimingOverhaul::Component(entity, id) : nullptr;
    }

    // The share left of the counter at `offset` on the counters, one where there is none.
    float Left(uint8_t* counters, ptrdiff_t offset) {
        uint8_t* counter = counters != nullptr ? Field<uint8_t*>(counters, offset) : nullptr;
        const float most = counter != nullptr ? Field<float>(counter, kCounterMost) : 0.0f;
        return most > 0.0f ? Field<float>(counter, kCounterLeft) / most : 1.0f;
    }
}

float AimingOverhaul::Pawn::Stamina(uint8_t* pawn) {
    return Left(PawnComponent(pawn, kCounters), kStamina);
}

float AimingOverhaul::Pawn::Health(uint8_t* pawn) {
    return HealthOf(PawnComponent(pawn, kCounters));
}

float AimingOverhaul::Pawn::HealthOf(uint8_t* counters) {
    return Left(counters, kHealth);
}

bool AimingOverhaul::Pawn::InVehicle(uint8_t* pawn) {
    return g_currentVehicle && g_currentVehicle(pawn) != nullptr;
}

bool AimingOverhaul::Pawn::GadgetOut(uint8_t* pawn) {
    return g_equippedGadget && g_equippedGadget(Data(pawn) + kInventory) != nullptr;
}

bool AimingOverhaul::Pawn::Healing(uint8_t* pawn) {
    uint8_t* driver = Driver(pawn);
    return driver != nullptr && g_belongs(driver, nullptr, &kHealingGroup);
}

bool AimingOverhaul::Pawn::HandlingGun(uint8_t* pawn) {
    uint8_t* driver = Driver(pawn);
    return driver == nullptr || std::ranges::any_of(kGunGroups, [driver](const uint32_t& group) {
        return g_belongs(driver, nullptr, &group);
    });
}

bool AimingOverhaul::Pawn::Position(uint8_t* pawn, float out[3]) {
    uint8_t* entity = Entity(pawn);
    if (entity == nullptr) {
        return false;
    }
    const float* place = &Field<float>(entity, kEntityPlace);
    std::copy_n(place, 3, out);
    return true;
}


bool AimingOverhaul::Pawn::ToWorld(uint8_t* pawn, const float v[3], float out[3]) {
    uint8_t* entity = Entity(pawn);
    if (entity == nullptr) {
        return false;
    }
    const float* axes = &Field<float>(entity, kEntityAxes);
    for (int k = 0; k < 3; ++k) {
        out[k] = v[0] * axes[k] + v[1] * axes[4 + k] + v[2] * axes[8 + k];
    }
    return true;
}

float AimingOverhaul::Pawn::Shake(uint8_t* pawn) {
    uint8_t* shaker = PawnComponent(pawn, kShaker);
    if (shaker == nullptr) {
        return 0.0f;
    }
    const float* angles = &Field<float>(shaker, kShake);
    return std::sqrt(angles[0] * angles[0] + angles[1] * angles[1] + angles[2] * angles[2]);
}
