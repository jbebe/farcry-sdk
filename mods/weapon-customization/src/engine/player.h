// The local player, the gun in their hands, and what the engine knows of that gun.
#pragma once

#include <cstdint>

namespace WeaponCustomization::Player {

// False, and logged, when this build lacks a call the plugin needs.
bool Install();

// The player's entity, which holds the mod's saved state; null outside a session.
void* Entity();

// The player's pawn data, which holds the sights' field of view among much else; null outside a session.
uint8_t* PawnData();

// Whether the player has the sights up.
bool SightsUp();

// The gun in hand, a CWeapon, or null for empty hands or a world not loaded.
uint8_t* GunInHand();

// Whether the player's interaction monitor holds something to use. A monitor that cannot be found is
// logged once and counts as something in reach.
bool SomethingInReach();

// Whether `weapon`, a CWeapon, is jammed.
bool Jammed(const void* weapon);

// The player's inventory, or null outside a session; Dunia::CInventory::ForEachWeapon walks it.
const uint8_t* Inventory();

// The CGraphicComponent of `weapon`, a CWeapon, or null.
uint8_t* GraphicOf(void* weapon);

// The archetype name of `weapon`, such as "weapons.Primary.AK47", valid while the weapon lives.
const char* ArchetypeOf(void* weapon);

// The sound a pull on an empty `weapon` plays: its id, which is Dunia::kNoSound for none, and type.
struct Click {
    uint32_t id;
    int32_t type;
};
Click ClickOf(void* weapon);

}
