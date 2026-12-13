// The local player's body and look, and entities by id. The look fields are DevTools' (src/engine/
// player.cpp); see docs/docs/engine-internals/first-person-aiming.md.
#include "engine/world.h"

#include "dunia/entity.h"
#include "dunia/player.h"
#include "fcse_api.h"

#include <cmath>

namespace {
    namespace CPawn = Dunia::CPawn;
    namespace CPawnDataContainer = Dunia::CPawnDataContainer;

    constexpr float kRadiansPerDegree = 0.0174532925f;
    constexpr float kQuarterTurn = 1.57079633f;

    uint8_t* PawnData() {
        void* pawn = DialogSystem::World::PlayerPawn();
        return pawn != nullptr ? CPawn::GetData(pawn) : nullptr;
    }
}

namespace DialogSystem::World {

bool Install() {
    if (!Dunia::CEntitySystem::RefFromId || !Dunia::CEntity::GetComponent ||
        !Dunia::CEntityProxy::Destruct || !Dunia::CMemMng::NFree || !Dunia::CFCXEditor::GetTerminal ||
        !CPawn::GetClassHierarchyInfoDecl) {
        FCSE::ApiPointer()->Log("world: entities or the player were not found in this build");
        return false;
    }
    return true;
}

void* Acquire(uint64_t id) {
    return id == 0 || id == UINT64_MAX ? nullptr : Dunia::CEntitySystem::ProxyOf(id);
}

void* PlayerEntity() {
    return Dunia::CTerminal::PlayerEntity(Dunia::CTerminal::Local());
}

void* PlayerPawn() {
    void* entity = PlayerEntity();
    const uint32_t classId = CPawn::ClassId();
    return entity != nullptr ? Dunia::CEntity::GetComponent(entity, nullptr, &classId) : nullptr;
}

bool Look(float* yaw, float* pitch) {
    void* entity = PlayerEntity();
    uint8_t* data = PawnData();
    if (entity == nullptr || data == nullptr) {
        return false;
    }
    const Dunia::Matrix44& matrix = Dunia::CEntity::Matrix(entity);
    *yaw = (std::atan2(matrix.ahead[1], matrix.ahead[0]) - kQuarterTurn) / kRadiansPerDegree;
    *pitch = Dunia::Field<float>(data + CPawn::kEffectiveData, CPawnDataContainer::kLookPitch) /
             kRadiansPerDegree;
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
    for (uint8_t* container : {data + CPawn::kDesiredData, data + CPawn::kEffectiveData}) {
        Dunia::Field<float>(container, CPawnDataContainer::kLookYaw) += turn;
        Dunia::Field<float>(container, CPawnDataContainer::kLookPitch) = pitch * kRadiansPerDegree;
        Dunia::Field<float>(container, CPawnDataContainer::kAimYaw) += turn;
        Dunia::Field<float>(container, CPawnDataContainer::kAimPitch) = pitch * kRadiansPerDegree;
    }
    return true;
}

}
