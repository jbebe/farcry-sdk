// Entities, and holding onto one safely.
//
// See docs/docs/engine-internals/free-camera-and-noclip.md for the holder layout and the
// by-value reference convention the monitor's SetFocus uses.
#include "engine/entity.h"

#include "dunia/entity.h"
#include "dunia/player.h"
#include "fcse_api.h"

#include <cmath>
#include <cstdint>

namespace {
    constexpr float kQuarterTurn = 1.57079633f;

    constexpr ptrdiff_t kMonitorFocusLow = 0x08;
    constexpr ptrdiff_t kMonitorFocusHigh = 0x0C;

    constexpr size_t kPhysicsEnabledSlot = 0xB4 / sizeof(void*);

    // Into the ghost camera's activate handler, the one place the engine tests the physics tag and
    // registers it.
    constexpr size_t kPhysicsTagFlag = 0x02;
    constexpr size_t kPhysicsTagRegisterCall = 0x0B;
    constexpr size_t kPhysicsTagValue = 0x11;

    using RegisterTagFn = void(__fastcall*)(void* unused);
    using SetPhysicsEnabledFn = void(__fastcall*)(void* physics, void* unused, int32_t enabled);

    FCSE::Relocation<uint8_t*> g_physicsTagSite{FCSE::Pattern(
        "83 3D ?? ?? ?? ?? 00 75 07 33 C9 E8 ?? ?? ?? ?? 68 ?? ?? ?? ?? 8B CE E8 ?? ?? ?? ?? 85 ED "
        "8B F8 75 0D 85 FF 75 09")};

    int32_t* g_physicsTagFlag = nullptr;
    uint32_t* g_physicsTag = nullptr;
    RegisterTagFn g_registerPhysicsTag = nullptr;
}

namespace DevTools::Entity {

void Install() {
    const FCSE_PluginAPI* api = FCSE::ApiPointer();

    if (g_physicsTagSite) {
        uint8_t* site = g_physicsTagSite.get();

        g_physicsTagFlag = *reinterpret_cast<int32_t**>(site + kPhysicsTagFlag);
        g_physicsTag = *reinterpret_cast<uint32_t**>(site + kPhysicsTagValue);
        g_registerPhysicsTag = Dunia::CallTarget<RegisterTagFn>(site + kPhysicsTagRegisterCall);
    }

    if (!Dunia::CEntityProxy::Destruct || !Dunia::CMemMng::NFree) {
        api->Log("entity: the proxy's destructor was not found in this build - references leak");
    }

    if (!Dunia::CEntitySystem::RefFromId || !Dunia::CEntity::GetComponent ||
        !Dunia::CEntity::SetPos) {
        api->Log("entity: not everything needed to reach or move an entity was found in this build");
    }
}

void* AcquireRef(uint64_t id) {
    // The invalid id, which the engine's own guard turns away.
    return id == UINT64_MAX ? nullptr : Dunia::CEntitySystem::ProxyOf(id);
}

void* AcquireFocusRef(void* monitor) {
    if (monitor == nullptr) {
        return nullptr;
    }
    const uint64_t low = Dunia::Field<uint32_t>(monitor, kMonitorFocusLow);
    const uint64_t high = Dunia::Field<uint32_t>(monitor, kMonitorFocusHigh);
    return AcquireRef(high << 32 | low);
}

void ReleaseRef(void*& ref) {
    if (ref == nullptr) {
        return;
    }
    Dunia::CEntityProxy::DecRef(ref);
    ref = nullptr;
}

void AddRef(void* ref) {
    if (ref != nullptr) {
        Dunia::CEntityProxy::IncRef(ref);
    }
}

uint32_t Id(const void* entity) {
    return entity != nullptr ? static_cast<uint32_t>(Dunia::CEntity::Id(entity)) : 0;
}

float Yaw(void* entity) {
    // Local +Y is forward and yaw is measured from +X, hence the quarter turn.
    const Dunia::Matrix44& matrix = Dunia::CEntity::Matrix(entity);
    return std::atan2(matrix.ahead[1], matrix.ahead[0]) - kQuarterTurn;
}

const char* Name(const void* entity) {
    return entity != nullptr ? Dunia::CEntity::Name(entity).Text() : "";
}

void* Component(void* entity, uint32_t classId) {
    return Dunia::CEntity::GetComponent ? Dunia::CEntity::GetComponent(entity, nullptr, &classId)
                                        : nullptr;
}

std::optional<Health> HealthOf(void* entity) {
    return CountersHealth(Component(entity, Dunia::CFCXCountersComponent::kClassId));
}

std::optional<Health> CountersHealth(const void* counters) {
    const auto* counter =
        counters != nullptr
            ? Dunia::Field<const void*>(counters, Dunia::CFCXCountersComponent::kHealth)
            : nullptr;
    if (counter == nullptr) {
        return std::nullopt;
    }
    return Health{Dunia::Field<float>(counter, Dunia::CCounter::kCurrentValue),
                  Dunia::Field<float>(counter, Dunia::CCounter::kMaxValue)};
}

void* PhysicsComponent(void* entity) {
    if (g_physicsTag == nullptr || !Dunia::CEntity::GetComponent) {
        return nullptr;
    }

    // The engine's own guard on every fetch of this tag.
    if (g_physicsTagFlag != nullptr && *g_physicsTagFlag == 0 && g_registerPhysicsTag != nullptr) {
        g_registerPhysicsTag(nullptr);
    }

    return Dunia::CEntity::GetComponent(entity, nullptr, g_physicsTag);
}

void SetPhysicsEnabled(void* physics, bool enabled) {
    if (physics != nullptr) {
        Dunia::Slot<SetPhysicsEnabledFn>(physics, kPhysicsEnabledSlot)(physics, nullptr,
                                                                        enabled ? 1 : 0);
    }
}

}
