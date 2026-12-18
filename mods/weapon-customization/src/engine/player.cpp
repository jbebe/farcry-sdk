// The local player, the gun in their hands, and what the engine knows of that gun.
#include "engine/player.h"

#include "dunia/entity.h"
#include "dunia/inventory.h"
#include "dunia/player.h"
#include "dunia/sound.h"
#include "fcse_api.h"

#include <utility>

namespace {
    using namespace Dunia;

    // The CPawnInteractionMonitor's class id, and its current target's entity handle in two halves,
    // both kNoTarget when nothing is in reach.
    constexpr uint32_t kInteractionMonitor = FCSE::Crc32("CPawnInteractionMonitor");
    constexpr ptrdiff_t kTargetLow = 0x18;
    constexpr ptrdiff_t kTargetHigh = 0x1C;
    constexpr uint32_t kNoTarget = 0xFFFFFFFF;

    uint8_t* Pawn() {
        void* player = WeaponCustomization::Player::Entity();
        const uint32_t pawn = CPawn::ClassId();
        return pawn != 0 ? CEntity::Component(player, pawn) : nullptr;
    }

    const uint8_t* FireProperties(void* weapon) {
        const auto* impl = Field<const uint8_t*>(weapon, CWeapon::kImplementation);
        const auto* strategy = impl != nullptr ? Field<const uint8_t*>(impl, SWeaponImpl::kFireStrategy) : nullptr;
        return strategy != nullptr ? Field<const uint8_t*>(strategy, CWeaponFireBulletStrategy::kProperties)
                                   : nullptr;
    }
}

namespace WeaponCustomization::Player {

bool Install() {
    const bool found = Dunia::CFCXEditor::GetTerminal && Dunia::CPawn::GetClassHierarchyInfoDecl &&
                       Dunia::CEntity::Lock && Dunia::CEntity::GetComponent &&
                       Dunia::CInventoryViewPawn::GetEquippedWeapon && Dunia::CWeapon::IsFireModeNotFullAuto;
    if (!found) {
        FCSE::Logf("player: the player or its inventory calls were not found in this build");
    }
    return found;
}

void* Entity() { return Dunia::CTerminal::PlayerEntity(Dunia::CTerminal::Local()); }

uint8_t* PawnData() {
    const uint8_t* pawn = Pawn();
    return pawn != nullptr ? Dunia::CPawn::GetData(pawn) : nullptr;
}

bool SightsUp() {
    const uint8_t* data = PawnData();
    return data != nullptr &&
           (Dunia::Field<uint8_t>(data, Dunia::CPawn::kEffectiveData + Dunia::CPawnDataContainer::kFlags) &
            Dunia::CPawnDataContainer::kIronsight) != 0;
}

uint8_t* GunInHand() {
    const uint8_t* pawn = Pawn();
    return pawn != nullptr ? Dunia::CInventoryViewPawn::GetEquippedWeapon(Dunia::CPawn::GetInventoryView(pawn),
                                                                         nullptr)
                           : nullptr;
}

bool SomethingInReach() {
    static bool logged = false;
    const uint8_t* monitor = Dunia::CEntity::Component(Entity(), kInteractionMonitor);
    if (monitor == nullptr) {
        if (!std::exchange(logged, true)) {
            FCSE::Logf("player: the player has no CPawnInteractionMonitor; the selector will not open");
        }
        return true;
    }
    return Dunia::Field<uint32_t>(monitor, kTargetLow) != kNoTarget ||
           Dunia::Field<uint32_t>(monitor, kTargetHigh) != kNoTarget;
}

bool Jammed(const void* weapon) {
    const auto* impl = Dunia::Field<const uint8_t*>(weapon, Dunia::CWeapon::kImplementation);
    return impl != nullptr && Dunia::Field<int32_t>(impl, Dunia::SWeaponImpl::kJams) > 0;
}

const uint8_t* Inventory() {
    const uint8_t* pawn = Pawn();
    return pawn != nullptr ? Dunia::Field<const uint8_t*>(Dunia::CPawn::GetInventoryView(pawn),
                                                          Dunia::CInventoryViewPawn::kInventory)
                           : nullptr;
}

uint8_t* GraphicOf(void* weapon) {
    return Dunia::CEntity::Component(FCSE::ApiPointer()->EntityData->EntityOf(weapon),
                                     Dunia::CGraphicComponent::kClassId);
}

const char* ArchetypeOf(void* weapon) {
    return Dunia::CEntity::NameOf(FCSE::ApiPointer()->EntityData->EntityOf(weapon));
}

Click ClickOf(void* weapon) {
    const uint8_t* properties = FireProperties(weapon);
    if (properties == nullptr) {
        return {Dunia::kNoSound, 0};
    }
    return {Dunia::Field<uint32_t>(properties, Dunia::CWeaponFireBulletProperties::kEmptySound),
            Dunia::Field<int32_t>(properties, Dunia::CWeaponFireBulletProperties::kEmptySoundType)};
}

}
