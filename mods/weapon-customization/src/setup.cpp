// The setup of each gun the player carries. See setup.h.
#include "setup.h"

#include "dunia/economy.h"
#include "engine/player.h"
#include "fcse_api.h"

#include <atomic>

namespace {
    using WeaponCustomization::GunTypes::GunType;
    namespace GunTypes = WeaponCustomization::GunTypes;
    using WeaponCustomization::Setup::Look;

    // The keys the setup is saved under on a gun's entity. A sight is saved as its place in its type's
    // list plus one, so that 0 is none chosen.
    constexpr const char* kFireMode = "WeaponCustomization.FireMode";
    constexpr const char* kSuppressor = "WeaponCustomization.Suppressor";
    constexpr const char* kLaser = "WeaponCustomization.Laser";
    constexpr const char* kSight = "WeaponCustomization.Sight";
    constexpr const char* kBare = "WeaponCustomization.Bare";

    constexpr const char* kKeys[] = {kFireMode, kSuppressor, kLaser, kSight, kBare};

    const FCSE_EntityDataAPI* Data() { return FCSE::ApiPointer()->EntityData; }

    int32_t SavedInt(void* weapon, const char* key) {
        int32_t value = 0;
        Data()->GetInt(Data()->EntityOf(weapon), key, &value);
        return value;
    }

    void Save(void* weapon, const char* key, int32_t value) {
        Data()->SetInt(Data()->EntityOf(weapon), key, value);
    }

    // A gun's saved choices, as saved.
    struct Choices {
        int mode = 0;
        bool suppressor = false;
        bool laser = false;
        size_t sight = 0;
        bool bare = false;
    };

    Choices Read(void* weapon, const GunType& type) {
        Choices setup;
        const int32_t mode = SavedInt(weapon, kFireMode);
        setup.mode = mode > 0 && mode < type.modes ? mode : 0;
        setup.suppressor = GunTypes::TakesSuppressor(type) && SavedInt(weapon, kSuppressor) != 0;
        setup.laser = GunTypes::TakesLaser(type) && SavedInt(weapon, kLaser) != 0;
        const int32_t sight = SavedInt(weapon, kSight);
        setup.sight = sight > 0 && static_cast<size_t>(sight) <= type.sightCount ? static_cast<size_t>(sight) : 0;
        setup.bare = SavedInt(weapon, kBare) != 0;
        return setup;
    }

    // The arms dealer's accessories, each kind for Nato then for Soviet guns: the item at bit n of the
    // owned set is kItems[n].
    enum Kind { kSuppressorItem, kHolo, kLaserItem, kMount };
    constexpr const char* kItems[] = {
        "nato suppressor", "soviet suppressor", "nato holo sight",    "soviet holo sight",
        "nato laser",      "soviet laser",      "nato scope mount",   "soviet scope mount",
    };
    // The items the player has bought, as bits, and above them whether Aiming Overhaul can draw sights.
    constexpr uint32_t kDrawn = 1u << std::size(kItems);
    std::atomic<uint32_t> g_owned{0};
    std::atomic<bool> g_sightsDrawn{true};

    size_t Bit(Kind kind, GunTypes::Bloc bloc) { return kind * 2 + static_cast<size_t>(bloc); }

    bool Owned(Kind kind, GunTypes::Bloc bloc) { return (g_owned >> Bit(kind, bloc) & 1) != 0; }

    bool Drawn() { return (g_owned & kDrawn) != 0; }

    // Whether the player can use `sight` on a gun of `type`, `bare` or not: a bare gun's own scope needs the
    // bloc's scope, the AR-16's scope on another gun the Nato one.
    bool Available(GunTypes::Sight sight, const GunType& type, bool bare) {
        switch (sight) {
        case GunTypes::Sight::Holo:
            return Drawn() && Owned(kHolo, type.bloc);
        case GunTypes::Sight::Ar16Scope:
            return Drawn() && Owned(kMount, GunTypes::Bloc::Nato);
        case GunTypes::Sight::OwnScope:
            return !bare || Owned(kMount, type.bloc);
        default:
            return true;
        }
    }

    size_t AvailableSights(const GunType& type, bool bare) {
        size_t count = 0;
        for (size_t i = 0; i < type.sightCount; ++i) {
            count += Available(type.sights[i], type, bare);
        }
        return count;
    }

    // The index in the type's list of the sight a gun has: the saved one when it can be used, else its base
    // one, the irons for a bare gun and the type's stock sight for any other.
    size_t SightIndex(const GunType& type, const Choices& setup) {
        const size_t base = setup.bare ? 0 : type.stockSight;
        const size_t saved = setup.sight > 0 ? setup.sight - 1 : base;
        return Available(type.sights[saved], type, setup.bare) ? saved : base;
    }

    Look Resolve(const GunType& type, const Choices& setup) {
        Look look;
        look.suppressor = setup.suppressor && Owned(kSuppressorItem, type.bloc);
        look.laser = setup.laser && Owned(kLaserItem, type.bloc);
        if (type.sightCount > 0) {
            look.sight = type.sights[SightIndex(type, setup)];
        }
        return look;
    }

    // The gun in hand, its type and its saved setup, read on the game thread and by the muzzle flash, which
    // runs there too.
    std::atomic<const void*> g_weapon{nullptr};
    const GunType* g_type = nullptr;
    Choices g_hand;

    // The type of the gun in hand when `weapon` is it and the mod knows the type, else null.
    const GunType* Current(void* weapon) { return weapon == g_weapon ? g_type : nullptr; }
}

namespace WeaponCustomization::Setup {

void Equip(void* weapon) {
    g_weapon = nullptr;
    g_type = weapon != nullptr ? GunTypes::TypeOf(Player::ArchetypeOf(weapon)) : nullptr;
    g_hand = g_type != nullptr ? Read(weapon, *g_type) : Choices();
    g_weapon = weapon;
}

const void* Weapon() { return g_weapon; }

void Forget() { g_weapon = nullptr; }

bool ReadOwned() {
    const uint8_t* wallet = Dunia::CEconomyComponent::Wallet(Player::Entity());
    if (wallet == nullptr) {
        return false;
    }
    uint32_t owned = g_sightsDrawn ? kDrawn : 0;
    for (size_t bit = 0; bit < std::size(kItems); ++bit) {
        if (Dunia::CEconomyComponent::IsBought(wallet, kItems[bit])) {
            owned |= 1u << bit;
        }
    }
    return g_owned.exchange(owned) != owned;
}

void SetSightsDrawn(bool drawn) { g_sightsDrawn = drawn; }

int Keys() {
    if (g_type == nullptr) {
        return 0;
    }
    int keys = 0;
    if (GunTypes::TakesSuppressor(*g_type) && Owned(kSuppressorItem, g_type->bloc)) {
        keys |= kKeySuppressor;
    }
    if (GunTypes::TakesLaser(*g_type) && Owned(kLaserItem, g_type->bloc)) {
        keys |= kKeyLaser;
    }
    if (AvailableSights(*g_type, g_hand.bare) >= 2) {
        keys |= kKeySight;
    }
    return keys;
}

bool CycleSight(void* weapon) {
    const GunType* type = Current(weapon);
    if (type == nullptr || AvailableSights(*type, g_hand.bare) < 2) {
        return false;
    }
    size_t next = SightIndex(*type, g_hand);
    do {
        next = (next + 1) % type->sightCount;
    } while (!Available(type->sights[next], *type, g_hand.bare));
    g_hand.sight = next + 1;
    Save(weapon, kSight, static_cast<int32_t>(g_hand.sight));
    return true;
}

bool CycleMode(void* weapon) {
    const GunType* type = Current(weapon);
    if (type == nullptr || type->modes < 2) {
        return false;
    }
    g_hand.mode = (g_hand.mode + 1) % type->modes;
    Save(weapon, kFireMode, g_hand.mode);
    return true;
}

bool ToggleSuppressor(void* weapon) {
    if (Current(weapon) == nullptr || !(Keys() & kKeySuppressor)) {
        return false;
    }
    g_hand.suppressor = !g_hand.suppressor;
    Save(weapon, kSuppressor, g_hand.suppressor);
    return true;
}

bool ToggleLaser(void* weapon) {
    if (Current(weapon) == nullptr || !(Keys() & kKeyLaser)) {
        return false;
    }
    g_hand.laser = !g_hand.laser;
    Save(weapon, kLaser, g_hand.laser);
    return true;
}

void MarkBare(void* weapon) { Save(weapon, kBare, 1); }

Kept Keep(void* component) {
    Kept kept;
    void* entity = Data()->EntityOf(component);
    for (size_t i = 0; i < std::size(kKeys); ++i) {
        if (Data()->GetInt(entity, kKeys[i], &kept.values[i])) {
            kept.present |= 1u << i;
        }
    }
    return kept;
}

void Restore(void* component, const Kept& kept) {
    if (kept.present == 0) {
        return;
    }
    void* entity = Data()->EntityOf(component);
    for (size_t i = 0; i < std::size(kKeys); ++i) {
        if (kept.present >> i & 1) {
            Data()->SetInt(entity, kKeys[i], kept.values[i]);
        }
    }
}

const GunTypes::GunType* Type() { return g_type; }

int Burst() { return g_type->bursts[g_hand.mode]; }

Look InHand() { return g_type != nullptr ? Resolve(*g_type, g_hand) : Look(); }

Look LookOf(const GunTypes::GunType& type, void* weapon) { return Resolve(type, Read(weapon, type)); }

bool MuzzleSuppressed(const void* weapon) { return weapon == g_weapon && InHand().suppressor; }

}
