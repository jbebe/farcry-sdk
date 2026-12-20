// The local terminal and its player, and the player's pawn: its data, stance, look and health.
#pragma once

#include "dunia/entity.h"
#include "dunia/memory.h"
#include "fcse_api.h"

#include <cstddef>
#include <cstdint>

namespace Dunia::CFCXEditor {

// The first terminal, the local player's, or null when there is none.
using GetTerminalFn = uint8_t*(__cdecl*)();
inline FCSE::Relocation<GetTerminalFn> GetTerminal{FCSE::Uplay(0x00831870)};

}

namespace Dunia::CTerminal {

// The CTerminalImpl.
inline constexpr ptrdiff_t kImplementation = 0x04;

// The embedded CTerminalCameraMonitor.
inline constexpr ptrdiff_t kCameraMonitor = 0xB8;

// The proxy of the player's entity, which the CTerminalImpl holds at +0x08.
inline constexpr ptrdiff_t kPlayerProxy = 0x08;

// The proxy of the terminal's player entity, or null.
inline uint8_t* PlayerProxy(const void* terminal) {
    if (terminal == nullptr) {
        return nullptr;
    }
    const uint8_t* implementation = Field<uint8_t*>(terminal, kImplementation);
    return implementation != nullptr ? Field<uint8_t*>(implementation, kPlayerProxy) : nullptr;
}

// The terminal's player entity, or null.
inline uint8_t* PlayerEntity(const void* terminal) {
    return CEntityProxy::EntityOf(PlayerProxy(terminal));
}

// The terminal's camera monitor, or null.
inline uint8_t* GetTerminalCameraMonitor(const void* terminal) {
    uint8_t* implementation =
        terminal != nullptr ? Field<uint8_t*>(terminal, kImplementation) : nullptr;
    return implementation != nullptr ? implementation + kCameraMonitor : nullptr;
}

// The local player's terminal, or null where there is none or the call is not mapped.
inline uint8_t* Local() {
    return CFCXEditor::GetTerminal ? CFCXEditor::GetTerminal() : nullptr;
}

}

namespace Dunia::CCounter {

// The counter's value and its most, in floats.
inline constexpr ptrdiff_t kCurrentValue = 0x10;
inline constexpr ptrdiff_t kMaxValue = 0x14;

}

namespace Dunia::CFCXCountersComponent {

inline constexpr uint32_t kClassId = FCSE::Crc32("CFCXCountersComponent");

// The health CCounter.
inline constexpr ptrdiff_t kHealth = 0x44;

}

namespace Dunia::CGOStateMachineDriver {

// Sends the state machine the signal `signal` (a CRC-32 of its name).
using SignalFn = void(__fastcall*)(uint8_t* driver, void* unused, uint32_t signal);
inline FCSE::Relocation<SignalFn> Signal{FCSE::Uplay(0x0029DA10)};

// Whether any track of the driver is in the state group `group` (a CRC-32 of its name).
using BelongsToGroupFn = bool(__fastcall*)(uint8_t* driver, void* unused, const uint32_t* group);
inline FCSE::Relocation<BelongsToGroupFn> BelongsToGroup{FCSE::Uplay(0x0029DBA0)};

}

namespace Dunia::CPawnDataContainer {

// A byte of flags.
inline constexpr ptrdiff_t kFlags = 0x04;
inline constexpr uint8_t kIronsight = 0x08;
inline constexpr uint8_t kSprint = 0x40;

// The look as three floats in radians, pitch first and yaw last; kAim repeats it.
inline constexpr ptrdiff_t kLook = 0x38;
inline constexpr ptrdiff_t kLookPitch = kLook;
inline constexpr ptrdiff_t kLookYaw = kLook + 2 * sizeof(float);
inline constexpr ptrdiff_t kAim = 0x44;
inline constexpr ptrdiff_t kAimPitch = kAim;
inline constexpr ptrdiff_t kAimYaw = kAim + 2 * sizeof(float);

// An int32 of the Stance wanted, or held in the effective block.
inline constexpr ptrdiff_t kStance = 0xA4;

enum class Stance : int32_t {
    Standing = 0,
    Crouched = 1,
};

}

namespace Dunia::CPawn {

// The proxy of the pawn's entity.
inline constexpr ptrdiff_t kEntityProxy = 0x08;

// The pawn's data, an SPawnImpl.
inline constexpr ptrdiff_t kData = 0x10;

// In the data, the CPawnDataContainers the pawn is asked for and the one it is in.
inline constexpr ptrdiff_t kDesiredData = 0x140;
inline constexpr ptrdiff_t kEffectiveData = 0x2D0;

// In the data, the iron-sight transition's field of view in radians.
inline constexpr ptrdiff_t kIronsightFieldOfView = 0xF4;

// In the data, the iron-sight transition's time in seconds, which every frame's easing reads.
inline constexpr ptrdiff_t kIronsightTransitionTime = 0xE8;

// In the data, the embedded inventory view.
inline constexpr ptrdiff_t kInventoryView = 0x4F0;

// The CGOStateMachineDriver the pawn drives.
inline constexpr size_t kGetStateDriverSlot = 0x78 / sizeof(void*);
using GetStateDriverFn = uint8_t*(__fastcall*)(uint8_t* pawn);

// CPawn's class hierarchy, and CPawn's own place in it.
using GetClassHierarchyInfoDeclFn = const uint8_t*(__cdecl*)();
inline FCSE::Relocation<GetClassHierarchyInfoDeclFn> GetClassHierarchyInfoDecl{
    FCSE::Uplay(0x00040A80)};
inline constexpr uint32_t kHierarchyIndex = 3;

// The adjusted value of `base` for the bonus `name` of `object` among the pawn's bonus plans; the
// engine adds `base` and the bonus, or subtracts them from `base` when `lowerIsBetter`.
using GetBonusFn = float(__fastcall*)(uint8_t* pawn, void* unused, const uint32_t* object,
                                      const uint32_t* name, float base, int32_t lowerIsBetter);
inline FCSE::Relocation<GetBonusFn> GetBonus{FCSE::Uplay(0x0007E280)};

inline uint8_t* GetEntityProxy(const void* pawn) {
    return Field<uint8_t*>(pawn, kEntityProxy);
}

inline uint8_t* GetData(const void* pawn) {
    return Field<uint8_t*>(pawn, kData);
}

inline uint8_t* GetDesiredData(const void* pawn) {
    return GetData(pawn) + kDesiredData;
}

inline uint8_t* GetEffectiveData(const void* pawn) {
    return GetData(pawn) + kEffectiveData;
}

inline uint8_t* GetInventoryView(const void* pawn) {
    return GetData(pawn) + kInventoryView;
}

// The pawn's state driver, or null.
inline uint8_t* GetStateDriver(uint8_t* pawn) {
    return Slot<GetStateDriverFn>(pawn, kGetStateDriverSlot)(pawn);
}

// The class id CPawn's components are found by, or 0 where the call is not mapped.
inline uint32_t ClassId() {
    return GetClassHierarchyInfoDecl
               ? CDynamicType::Id(GetClassHierarchyInfoDecl(), kHierarchyIndex)
               : 0;
}

}

namespace Dunia::CPawnInputListener {

// The listener's pawn.
inline constexpr ptrdiff_t kPawn = 0x20;

}
