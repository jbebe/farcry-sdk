// The pawn's inventory: the weapon or gadget in hand, its ammo and reliability, its wielder.
#pragma once

#include "dunia/memory.h"
#include "fcse_api.h"

#include <cstddef>
#include <cstdint>

namespace Dunia::CInventoryViewPawn {

// The view's inventory, the SInventoryViewPawnImpl, which the calls named `inventory` below take.
inline constexpr ptrdiff_t kInventory = 0x04;

// The weapon in hand, or null. Takes the view.
using GetEquippedWeaponFn = uint8_t*(__fastcall*)(uint8_t* view, void* unused);
inline FCSE::Relocation<GetEquippedWeaponFn> GetEquippedWeapon{FCSE::Uplay(0x00127DA0)};

// The gadget in hand, or null. Takes the view.
using GetEquippedGadgetFn = uint8_t*(__fastcall*)(uint8_t* view, void* unused);
inline FCSE::Relocation<GetEquippedGadgetFn> GetEquippedGadget{FCSE::Uplay(0x00129E20)};

// The gadget of the category `category` (a CRC-32 of its name), or null. Takes the view.
using GetGadgetFromCategoryFn = uint8_t*(__fastcall*)(uint8_t* view, void* unused,
                                                      const uint32_t* category);
inline FCSE::Relocation<GetGadgetFromCategoryFn> GetGadgetFromCategory{FCSE::Uplay(0x00129DF0)};

// The rounds carried of the ammo type `ammoType` (a CRC-32 of its name), outside the clip. Takes
// the view.
using GetAmmoFn = int32_t(__fastcall*)(const uint8_t* view, void* unused, const uint32_t* ammoType);
inline FCSE::Relocation<GetAmmoFn> GetAmmo{FCSE::Uplay(0x00126000)};

// The weapon of the category `category` (a CRC-32 of its name), or null. Takes the inventory.
using GetWeaponFromCategoryFn = uint8_t*(__fastcall*)(uint8_t* inventory, void* unused,
                                                      const uint32_t* category);
inline FCSE::Relocation<GetWeaponFromCategoryFn> GetWeaponFromCategory{FCSE::Uplay(0x00128FB0)};

// Draws the weapon of the category `category` at once. Takes the inventory.
using ForceSelectWeaponFn = void(__fastcall*)(uint8_t* inventory, void* unused,
                                              const uint32_t* category);
inline FCSE::Relocation<ForceSelectWeaponFn> ForceSelectWeapon{FCSE::Uplay(0x0012B9B0)};

// Adds a weapon made from the archetype named `archetype`; false when the inventory already has one
// of it or none could be made. Takes the inventory.
using AddWeaponFn = bool(__fastcall*)(uint8_t* inventory, void* unused, const char* archetype);
inline FCSE::Relocation<AddWeaponFn> AddWeapon{FCSE::Uplay(0x0012B540)};

// Drops `weapon`. Takes the inventory.
using DropWeaponFn = uint8_t*(__fastcall*)(uint8_t* inventory, void* unused, uint8_t* weapon,
                                           int32_t flag);
inline FCSE::Relocation<DropWeaponFn> DropWeapon{FCSE::Uplay(0x0012DB20)};

}

namespace Dunia::CEquipmentBase {

// The category of a weapon or gadget, a pointer to its CRC-32.
inline constexpr size_t kGetCategorySlot = 0x8C / sizeof(void*);
using GetCategoryFn = const uint32_t*(__fastcall*)(void* equipment);

// The pawn holding the equipment, or null.
using GetWielderFn = uint8_t*(__fastcall*)(uint8_t* equipment);
inline FCSE::Relocation<GetWielderFn> GetWielder{FCSE::Uplay(0x00156BA0)};

}

namespace Dunia::CWeapon {

// The SWeaponImpl.
inline constexpr ptrdiff_t kImplementation = 0x24;

// The rounds in the clip.
using GetAmmoInClipFn = int32_t(__fastcall*)(uint8_t* weapon, void* unused);
inline FCSE::Relocation<GetAmmoInClipFn> GetAmmoInClip{FCSE::Uplay(0x0012E950)};

// Sets the rounds in the clip and the rounds remembered for it, to `rounds` or the most the clip
// holds.
using SetRememberedAmmoInClipFn = void(__fastcall*)(uint8_t* weapon, void* unused, int32_t rounds);
inline FCSE::Relocation<SetRememberedAmmoInClipFn> SetRememberedAmmoInClip{FCSE::Uplay(0x0012F850)};

}

namespace Dunia::SWeaponImpl {

// The CWeaponPropertiesCommon.
inline constexpr ptrdiff_t kProperties = 0x04;

// The weapon's reliability and its most, in floats.
inline constexpr ptrdiff_t kReliability = 0x0C;
inline constexpr ptrdiff_t kMaxReliability = 0x10;

}

namespace Dunia::CGOStateEventInventory {

// The inventory key's action for `pawn`: toggles the gadget in hand.
using ToggleGadgetFn = void(__fastcall*)(uint8_t* action, void* unused, uint8_t* pawn);
inline FCSE::Relocation<ToggleGadgetFn> ToggleGadget{FCSE::Uplay(0x00CE2440)};

}
