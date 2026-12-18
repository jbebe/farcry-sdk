// The gun types the mod knows. See gun_types.h.
#include "gun_types.h"

#include "fcse_api.h"

#include <cstring>

namespace {
    using namespace WeaponCustomization::GunTypes;

    constexpr ManagedPart Part(const char* name, int elsewhere, Shown shownOnPlayers,
                               Sight sight = Sight::Irons) {
        return {name, FCSE::Crc32(name), elsewhere, shownOnPlayers, sight};
    }

    constexpr ManagedPart kCan = Part("SUPPRESSOR_LOD0", kHidden, Shown::WithSuppressor);
    constexpr ManagedPart kScopeBody = Part("SCOPE_BODY_LOD0", kShown, Shown::WithSight, Sight::OwnScope);
    constexpr ManagedPart kHolo = Part("HOLO_LOD0", kHidden, Shown::WithSight, Sight::Holo);
    constexpr ManagedPart kScopeAr16 = Part("SCOPE_AR16_LOD0", kHidden, Shown::WithSight, Sight::Ar16Scope);
    constexpr ManagedPart kScopePso = Part("SCOPE_PSO_LOD0", kHidden, Shown::WithSight, Sight::PsoScope);

    constexpr ManagedPart kRearSight = Part("REAR_SIGHT_LOD0", kHidden, Shown::WithoutScope);
    constexpr ManagedPart kFrontSight = Part("FRONT_SIGHT_LOD0", kHidden, Shown::WithoutScope);

    constexpr ManagedPart kLaser = Part("LASER_LOD0", kHidden, Shown::WithLaser);
    // The stock sight picture, a miniature scope at the eye. The engine hides it until the scope is up, but
    // not with bUseHiResScope off, so on the player's own-scope guns it is hidden while that sight is not in
    // use (and so already hidden when the engine takes it back). Every other gun is the engine's.
    constexpr ManagedPart kScopePicture = Part("SCOPE_HI_LOD0", kEngine, Shown::EngineWithSight, Sight::OwnScope);

    constexpr ManagedPart kStockFolded = Part("STOCK_FOLDED_LOD0", kShown, Shown::Never);
    constexpr ManagedPart kStockOpen = Part("STOCK_OPEN_LOD0", kHidden, Shown::Always);

    // Every managed part once, which is all a hash has to be looked up in.
    constexpr ManagedPart kManaged[] = {kCan,   kScopeBody,   kHolo,        kScopeAr16, kScopePso,
                                        kLaser, kScopePicture, kStockFolded, kStockOpen, kRearSight, kFrontSight};

    // The rows the rifles share: the parts with and without a can, and the three sights. Which goes on
    // which gun is what a mercenary could have fitted in 2008: the AK's 4x scope is the Soviet PSO-1 on
    // its side rail, and no 4x scope goes on a 9 mm gun.
    using PartList = std::array<ManagedPart, GunType::kMostParts>;
    using SightList = std::array<Sight, GunType::kMostSights>;
    constexpr PartList kRifleParts = {kCan, kHolo, kScopeAr16, kLaser};
    constexpr SightList kHoloAr16Sights = {Sight::Irons, Sight::Holo, Sight::Ar16Scope};

    constexpr const char* kAk47 = "weapons.Primary.AK47";

    // A part of a stock gun that an added one replaces is shown by default; an added one is hidden.
    constexpr GunType kGunTypes[] = {
        {kAk47, 2, {0, 1}, {kCan, kHolo, kScopePso, kLaser}, 4, Shot::Automatic,
         {Sight::Irons, Sight::Holo, Sight::PsoScope}, 3, 0, nullptr, Bloc::Soviet},
        {"weapons.Primary.FNFAL", 2, {0, 1}, kRifleParts, 4, Shot::Automatic, kHoloAr16Sights, 3, 0, nullptr},
        {"weapons.Primary.G3KA4", 2, {0, 1}, kRifleParts, 4, Shot::Automatic, kHoloAr16Sights, 3, 0, nullptr},
        {"weapons.Primary.M16", 2, {3, 1}, {kCan, kScopeBody, kScopePicture, kHolo, kLaser, kRearSight}, 6, Shot::Automatic,
         {Sight::Irons, Sight::Holo, Sight::OwnScope}, 3, 2, nullptr},
        {"weapons.Primary.MP5", 2, {0, 1}, {kHolo, kLaser}, 2, Shot::Automatic, {Sight::Irons, Sight::Holo}, 2, 0,
         nullptr},
        {"weapons.Primary.USAS12", 2, {0, 1}, {kLaser}, 1, Shot::Automatic},
        {"weapons.Primary.SPAS12", 1, {0, 0}, {kStockFolded, kStockOpen, kHolo, kLaser}, 4, Shot::Automatic,
         {Sight::Irons, Sight::Holo}, 2, 0, nullptr},
        {"weapons.Primary.Ithaca", 1, {0, 0}, {kHolo, kLaser}, 2, Shot::Single, {Sight::Irons, Sight::Holo}, 2, 0,
         nullptr},
        {"weapons.Primary.Dragunov", 1, {0, 0}, {kScopeBody, kScopePicture}, 2, Shot::Single,
         {Sight::Irons, Sight::OwnScope}, 2, 1, kAk47, Bloc::Soviet},
        {"weapons.Special.M249_Saw", 1, {0, 0}, {kHolo, kScopeAr16, kLaser}, 3, Shot::Automatic, kHoloAr16Sights,
         3, 0, nullptr},
        {"weapons.Special.PKM", 1, {0, 0}, {kHolo, kLaser}, 2, Shot::Automatic, {Sight::Irons, Sight::Holo}, 2, 0,
         nullptr, Bloc::Soviet},
        {"weapons.Secondary.Uzi", 2, {0, 1}, {kCan, kLaser}, 2, Shot::Automatic},
        {"weapons.Secondary.MAC10", 2, {0, 1}, {kCan, kLaser}, 2, Shot::Automatic},
        // The Springfield: its own iron sights by default, the scope an attachment; the irons use the AK's field of view.
        {"weapons.Special.M1903", 1, {0, 0}, {kCan, kScopeBody, kScopePicture, kRearSight, kFrontSight}, 5,
         Shot::Single, {Sight::Irons, Sight::OwnScope}, 2, 0, kAk47},
        // The pistols take a laser on the trigger guard; the 6P9 is the suppressed pistol.
        {"weapons.Secondary.DesertEagle", 1, {0, 0}, {kLaser}, 1, Shot::Single},
        {"weapons.Secondary.Star45", 1, {0, 0}, {kLaser}, 1, Shot::Single},
    };
    static_assert(sizeof(kGunTypes) / sizeof(kGunTypes[0]) == kTypeCount);

    bool EndsName(const char* rest) { return rest[0] == '\0' || rest[0] == '.'; }
}

namespace WeaponCustomization::GunTypes {

size_t Index(const GunType& type) { return static_cast<size_t>(&type - kGunTypes); }

const GunType& At(size_t index) { return kGunTypes[index]; }

bool TakesSuppressor(const GunType& type) { return PartOf(type, kCan.hash) != nullptr; }

bool TakesLaser(const GunType& type) { return PartOf(type, kLaser.hash) != nullptr; }

const GunType* TypeOf(const char* name) {
    for (const GunType& type : kGunTypes) {
        const size_t length = std::strlen(type.archetype);
        if (std::strncmp(name, type.archetype, length) == 0 && EndsName(name + length)) {
            return &type;
        }
    }
    return nullptr;
}

const ManagedPart* Managed(uint32_t hash) {
    for (const ManagedPart& part : kManaged) {
        if (part.hash == hash) {
            return &part;
        }
    }
    return nullptr;
}

const ManagedPart* PartOf(const GunType& type, uint32_t hash) {
    for (size_t i = 0; i < type.partCount; ++i) {
        if (type.parts[i].hash == hash) {
            return &type.parts[i];
        }
    }
    return nullptr;
}

}
