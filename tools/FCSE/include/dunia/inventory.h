// The pawn's inventory: the weapon or gadget in hand, its ammo and reliability, its wielder.
#pragma once

#include "dunia/entity.h"
#include "dunia/memory.h"
#include "fcse_api.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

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

// Gives the arms the animation set of what is coming to hand, read from its equipment. Takes the
// inventory.
using UpdateEquipAnimFn = void(__fastcall*)(uint8_t* inventory, void* unused);
inline FCSE::Relocation<UpdateEquipAnimFn> UpdateEquipAnim{FCSE::Uplay(0x0012A6F0)};

}

namespace Dunia::CInventory {

// The items: a pointer to the array of item pointers, then how many.
inline constexpr ptrdiff_t kItems = 0x04;

// The item's vtable slots: its class hierarchy, and the weapon of a weapon item.
inline constexpr size_t kItemHierarchySlot = 1;
inline constexpr size_t kItemWeaponSlot = 0x14 / sizeof(void*);

// CInventoryItemWeapon's class id, built on first use and then read from the data.
using BuildWeaponItemTypeFn = void*(__cdecl*)();
inline FCSE::Relocation<BuildWeaponItemTypeFn> BuildWeaponItemType{FCSE::Uplay(0x00126210)};
inline FCSE::Relocation<const uint32_t*> WeaponItemType{FCSE::Uplay(0x00FE46EC)};

// Calls `fn` with the CWeapon of each weapon item of `inventory`, the machete too.
template <class Fn>
void ForEachWeapon(const uint8_t* inventory, Fn fn) {
    if (!BuildWeaponItemType || !WeaponItemType) {
        return;
    }
    BuildWeaponItemType();
    const uint32_t weaponItem = *WeaponItemType.get();
    const auto* list = Field<const uint8_t*>(inventory, kItems);
    uint8_t* const* items = Field<uint8_t* const*>(list, 0);
    const auto count = Field<uint32_t>(list, sizeof(void*));
    for (uint32_t i = 0; i < count; ++i) {
        using HierarchyFn = const uint8_t*(__fastcall*)(void* item, void* unused);
        const uint8_t* hierarchy = Slot<HierarchyFn>(items[i], kItemHierarchySlot)(items[i], nullptr);
        bool isWeapon = false;
        for (uint32_t id = 0; id < CDynamicType::Depth(hierarchy) && !isWeapon; ++id) {
            isWeapon = CDynamicType::Id(hierarchy, id) == weaponItem;
        }
        if (!isWeapon) {
            continue;
        }
        using ItemWeaponFn = uint8_t*(__fastcall*)(void* item, void* unused);
        if (uint8_t* weapon = Slot<ItemWeaponFn>(items[i], kItemWeaponSlot)(items[i], nullptr)) {
            fn(weapon);
        }
    }
}

}

namespace Dunia::CEquipmentBase {

// The category of a weapon or gadget, a pointer to its CRC-32.
inline constexpr size_t kGetCategorySlot = 0x8C / sizeof(void*);
using GetCategoryFn = const uint32_t*(__fastcall*)(void* equipment);

// The pawn holding the equipment, or null.
using GetWielderFn = uint8_t*(__fastcall*)(uint8_t* equipment);
inline FCSE::Relocation<GetWielderFn> GetWielder{FCSE::Uplay(0x00156BA0)};

}

namespace Dunia::CFCXWeapon {

// A byte: whether the weapon may show its scope picture, bUseHiResScope.
inline constexpr ptrdiff_t kUseHiResScope = 0x85;

}

namespace Dunia::CWeapon {

// The SWeaponImpl.
inline constexpr ptrdiff_t kImplementation = 0x24;

// Nonzero when the weapon's fire mode is a round a pull, single shot or with a bolt worked between; 0 for
// full auto.
using IsFireModeNotFullAutoFn = uint32_t(__fastcall*)(const uint8_t* weapon);
inline FCSE::Relocation<IsFireModeNotFullAutoFn> IsFireModeNotFullAuto{FCSE::Uplay(0x0012EEC0)};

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

// The eye's offset down the sights, three floats: x right, y ahead, z up, CameraOffsetIronsight.
inline constexpr ptrdiff_t kCameraOffsetIronsight = 0x78;

// The weapon's fire strategy, or null.
inline constexpr ptrdiff_t kFireStrategy = 0x54;

// The jams left to clear, an int; CWeapon::IsJammed is this above nought.
inline constexpr ptrdiff_t kJams = 0x18;

// The weapon's reliability and its most, in floats.
inline constexpr ptrdiff_t kReliability = 0x0C;
inline constexpr ptrdiff_t kMaxReliability = 0x10;

}

namespace Dunia::CWeaponFireBulletStrategy {

// The weapon it belongs to, and the CWeaponFireBulletProperties it reads, which every weapon of
// one archetype shares.
inline constexpr ptrdiff_t kWeapon = 0x40;
inline constexpr ptrdiff_t kProperties = 0x50;

// The index of the muzzle bone (FX_FIRE) in the weapon's skeleton, -1 for none.
inline constexpr ptrdiff_t kMuzzleNode = 0x54;

// Spawns the muzzle flash at the muzzle bone's world matrix. Takes the strategy.
using SpawnMuzzleFlashFn = void(__fastcall*)(uint8_t* strategy);
inline FCSE::Relocation<SpawnMuzzleFlashFn> SpawnMuzzleFlash{FCSE::Uplay(0x00111E40)};

// Asks the muzzle flash manager (this) for the shot's scene light; ApplyDelayBullet is its only caller,
// right after SpawnMuzzleFlash. Ten stack arguments (RET 0x28), none read here.
using RequestMuzzleLightFn = void(__fastcall*)(void* manager, void* unused, uint32_t, uint32_t, uint32_t, uint32_t,
                                               uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);
inline FCSE::Relocation<RequestMuzzleLightFn> RequestMuzzleLight{FCSE::Uplay(0x0016A3A0)};

}

namespace Dunia::CWeaponProperties {

// The CWeaponFireBulletProperties of a gun, which the weapon's CWeaponProperties points at.
inline constexpr ptrdiff_t kFireStrategyProperties = 0x10;

// Where the CWeaponPropertiesCommon lies in it, embedded: the address of the common block, not a
// pointer read from it, is what SWeaponImpl::kProperties holds.
inline constexpr ptrdiff_t kCommon = 0x14;

}

namespace Dunia::CWeaponPropertiesCommon {

// The iron-sight field of view in radians, fIronsightFOV.
inline constexpr ptrdiff_t kIronsightFOV = 0xE4;

// The seconds the sights take to come up, fIronsightTransitionTime.
inline constexpr ptrdiff_t kIronsightTransitionTime = 0xEC;

}

namespace Dunia::CWeaponsPropertiesRepository {

// Where the game keeps its one repository of weapon properties, keyed by weapon archetype name.
inline FCSE::Relocation<uint8_t**> InstancePointer{FCSE::Uplay(0x00FE2DB0)};

// What the repository keeps for each request: five words, never read back until the request is
// withdrawn, so zeros do.
struct Request {
    uint32_t words[5];
};

// The CWeaponProperties of the archetype named `name` (such as weapons.Primary.MP5), made and kept
// on the first request by any weapon of that name, or null when there is none. Takes the
// repository; counts the request.
using LoadWeaponPropertiesFn = uint8_t*(__fastcall*)(uint8_t* repository, void* unused,
                                                     const EngineString<char>* name, Request request);
inline FCSE::Relocation<LoadWeaponPropertiesFn> LoadWeaponProperties{FCSE::Uplay(0x000C2000)};

// The CWeaponProperties of the archetype `name`, loaded if no gun of it has been; null when there
// is none or the repository is not up.
inline const uint8_t* Load(const char* name) {
    if (!LoadWeaponProperties || !InstancePointer || *InstancePointer.get() == nullptr) {
        return nullptr;
    }
    const auto text = EngineString<char>::Of(name, std::strlen(name));
    return LoadWeaponProperties(*InstancePointer.get(), nullptr, &text, {});
}

}

namespace Dunia::CWeaponFireBulletProperties {

// The size of the object, which the weapon's CWeaponProperties allocates once per archetype.
inline constexpr size_t kSize = 0x508;

// MuzzleStims, the stims each shot sends from the muzzle, how far soldiers hear it: an array of
// 8-byte entries, each a CEntityEventStims pointer at +4, and its count.
inline constexpr ptrdiff_t kMuzzleStims = 0x1A4;
inline constexpr ptrdiff_t kMuzzleStimsCount = 0x1A8;

// The most rounds one pull of the trigger fires, 0 for no limit.
inline constexpr ptrdiff_t kBurstLength = 0x218;

// The fire sounds, each an id (kNoSound for none): the first-person single shot, automatic start and
// stop and their echoes, then the third person's, with the empty click (kEmptySound) in the middle.
// The first-person ones begin at kSingleSound and the third person's end at kSoundsEnd.
inline constexpr ptrdiff_t kSingleSound = 0x454;
inline constexpr ptrdiff_t kStartSound = 0x45C;
inline constexpr ptrdiff_t kStopSound = 0x460;
inline constexpr ptrdiff_t kThirdSingleSound = 0x47C;
inline constexpr ptrdiff_t kThirdStartSound = 0x480;
inline constexpr ptrdiff_t kThirdStopSound = 0x484;
inline constexpr ptrdiff_t kSingleEchoSound = 0x490;
inline constexpr ptrdiff_t kStartEchoSound = 0x498;
inline constexpr ptrdiff_t kStopEchoSound = 0x49C;
inline constexpr ptrdiff_t kSoundsEnd = 0x4A0;

// The id and the type of the sound a pull on an empty gun plays, `sndEmptyWeapon`.
inline constexpr ptrdiff_t kEmptySound = 0x474;
inline constexpr ptrdiff_t kEmptySoundType = 0x478;

// Spawns the puff of one bullet hit, an SPhysRayHit (dunia/ray.h); `shooter` is the shooter's entity
// proxy, a handle passed by value.
using SpawnBulletPuffFn = void(__fastcall*)(uint8_t* properties, void* unused, void* shooter,
                                            const uint8_t* hit, char flag);
inline FCSE::Relocation<SpawnBulletPuffFn> SpawnBulletPuff{FCSE::Uplay(0x000FAAB0)};

}

namespace Dunia::CGOStateEventInventory {

// The inventory key's action for `pawn`: toggles the gadget in hand.
using ToggleGadgetFn = void(__fastcall*)(uint8_t* action, void* unused, uint8_t* pawn);
inline FCSE::Relocation<ToggleGadgetFn> ToggleGadget{FCSE::Uplay(0x00CE2440)};

}
