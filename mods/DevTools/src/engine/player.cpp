// The local player, and what hangs off it.
#include "engine/player.h"

#include "dunia/entity.h"
#include "dunia/player.h"
#include "dunia/vehicle.h"
#include "engine/entity.h"
#include "fcse_api.h"

#include <cmath>
#include <cstdint>

namespace {
    namespace CPawn = Dunia::CPawn;
    namespace CPawnDataContainer = Dunia::CPawnDataContainer;

    // The look in the pawn's desired and effective data, each kept twice: pitch is up positive and
    // yaw left positive, in radians.
    // See docs/docs/engine-internals/first-person-aiming.md#the-look.
    constexpr ptrdiff_t kLooks[] = {CPawn::kDesiredData, CPawn::kEffectiveData};
    constexpr ptrdiff_t kLookPitches[] = {CPawnDataContainer::kLookPitch,
                                          CPawnDataContainer::kAimPitch};
    constexpr ptrdiff_t kLookYaws[] = {CPawnDataContainer::kLookYaw, CPawnDataContainer::kAimYaw};
}

namespace DevTools::Player {

void Install() {
    const FCSE_PluginAPI* api = FCSE::ApiPointer();
    if (!Dunia::CFCXEditor::GetTerminal) {
        api->Log("player: the local player accessor was not found in this build");
    }
    if (!Dunia::CVehicle::GetCurrentVehicle) {
        api->Log("player: CVehicle::GetCurrentVehicle was not found in this build");
    }
    if (!CPawn::GetClassHierarchyInfoDecl) {
        api->Log("player: the pawn's class was not found in this build");
    }
}

void* Local() { return Dunia::CTerminal::Local(); }

void* Entity() {
    return Dunia::CTerminal::PlayerEntity(Local());
}

void* Pawn() {
    void* entity = Entity();
    const uint32_t classId = CPawn::ClassId();
    return entity != nullptr && classId != 0 ? Entity::Component(entity, classId) : nullptr;
}

void* Vehicle(void* pawn) {
    return pawn != nullptr && Dunia::CVehicle::GetCurrentVehicle
               ? Dunia::CVehicle::GetCurrentVehicle(static_cast<uint8_t*>(pawn))
               : nullptr;
}

namespace {
    uint8_t* Data() {
        void* pawn = Pawn();
        return pawn != nullptr ? CPawn::GetData(pawn) : nullptr;
    }
}

bool FaceLook(std::optional<float> yawDegrees, std::optional<float> pitchDegrees) {
    uint8_t* data = Data();
    if (data == nullptr) {
        return false;
    }

    // The look's yaw is turned by its difference to the body's, which it is not measured against.
    float turn = 0.0f;
    if (yawDegrees) {
        void* ref = Entity::AcquireFocusRef(CameraMonitor());
        if (void* entity = Dunia::CEntityProxy::EntityOf(ref)) {
            turn = std::remainder(*yawDegrees - Entity::Degrees(Entity::Yaw(entity)), 360.0f) *
                   Entity::kRadiansPerDegree;
        }
        Entity::ReleaseRef(ref);
    }

    for (const ptrdiff_t look : kLooks) {
        for (int copy = 0; copy < 2; ++copy) {
            Dunia::Field<float>(data, look + kLookYaws[copy]) += turn;
            if (pitchDegrees) {
                Dunia::Field<float>(data, look + kLookPitches[copy]) =
                    *pitchDegrees * Entity::kRadiansPerDegree;
            }
        }
    }
    return true;
}

float LookPitch() {
    uint8_t* data = Data();
    return data != nullptr
               ? Dunia::Field<float>(data, CPawn::kEffectiveData + CPawnDataContainer::kLookPitch)
               : 0.0f;
}

bool Crouched() {
    uint8_t* data = Data();
    return data != nullptr &&
           Dunia::Field<int32_t>(data, CPawn::kEffectiveData + CPawnDataContainer::kStance) ==
               static_cast<int32_t>(CPawnDataContainer::Stance::Crouched);
}

void* CameraMonitor(void* local) { return Dunia::CTerminal::GetTerminalCameraMonitor(local); }

void* CameraMonitor() { return CameraMonitor(Local()); }

bool ObjectIsLive(void* object, void* vtable, void* local) {
    if (object == nullptr || vtable == nullptr || local == nullptr) {
        return false;
    }
    return *reinterpret_cast<void**>(object) == vtable;
}

}
