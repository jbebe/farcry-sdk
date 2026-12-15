// The setup of each gun type. See setup.h.
#include "setup.h"

#include "dunia/economy.h"
#include "engine/player.h"
#include "fcse_api.h"

#include <array>
#include <atomic>
#include <string>

namespace {
    using WeaponCustomization::GunTypes::GunType;
    namespace GunTypes = WeaponCustomization::GunTypes;

    constexpr const char* kSuppressorReach = "WeaponCustomization.SuppressorReach";

    std::string KeyOf(const GunType& type, const char* field) {
        return std::string("WeaponCustomization.") + type.archetype + "." + field;
    }

    int32_t Saved(const GunType& type, const char* field) {
        int32_t value = 0;
        if (void* player = WeaponCustomization::Player::Entity()) {
            FCSE::ApiPointer()->EntityData->GetInt(player, KeyOf(type, field).c_str(), &value);
        }
        return value;
    }

    void Save(const GunType& type, const char* field, int32_t value) {
        FCSE::ApiPointer()->EntityData->SetInt(WeaponCustomization::Player::Entity(), KeyOf(type, field).c_str(),
                                               value);
    }

    // The saved suppressor, laser and sight of a type, read from the player's entity when it changes
    // and kept up to date by the toggles, so that no draw reads the entity's data.
    struct Cached {
        std::atomic<bool> suppressor{false};
        std::atomic<bool> laser{false};
        std::atomic<size_t> sight{0};
    };
    std::array<Cached, GunTypes::kTypeCount> g_cache;
    const void* g_entity = nullptr;
    bool g_loaded = false;

    Cached& Of(const GunType& type) { return g_cache[GunTypes::Index(type)]; }

    // The index of a type's sight in the saved setup, one more than in its list so that 0 is "none
    // chosen".
    size_t SightIndex(const GunType& type) {
        const int32_t saved = Saved(type, "Sight");
        return saved > 0 && static_cast<size_t>(saved) <= type.sightCount ? static_cast<size_t>(saved) - 1
                                                                          : type.stockSight;
    }

    // The arms dealer's accessories, each kind for Nato then for Soviet guns: the item at bit n of the
    // owned set is kItems[n].
    enum Kind { kSuppressor, kHolo, kLaser, kMount };
    constexpr const char* kItems[] = {
        "nato suppressor",  "soviet suppressor",  "nato holo sight",  "soviet holo sight",
        "nato laser",       "soviet laser",       "nato scope mount", "soviet scope mount",
    };
    // The items the player has bought, as bits.
    std::atomic<uint32_t> g_owned{0};

    size_t Bit(Kind kind, GunTypes::Bloc bloc) { return kind * 2 + static_cast<size_t>(bloc); }

    bool Owned(Kind kind, GunTypes::Bloc bloc) { return (g_owned >> Bit(kind, bloc) & 1) != 0; }

    // Whether the player can use `sight` on a gun of `bloc`.
    bool Available(GunTypes::Sight sight, GunTypes::Bloc bloc) {
        switch (sight) {
        case GunTypes::Sight::Holo:
            return Owned(kHolo, bloc);
        case GunTypes::Sight::Ar16Scope:
            return Owned(kMount, GunTypes::Bloc::Nato);
        case GunTypes::Sight::PsoScope:
            return Owned(kMount, GunTypes::Bloc::Soviet);
        default:
            return true;
        }
    }

    size_t AvailableSights(const GunType& type) {
        size_t count = 0;
        for (size_t i = 0; i < type.sightCount; ++i) {
            count += Available(type.sights[i], type.bloc);
        }
        return count;
    }

    // The index in the type's list of the sight it has: the saved one when it can be used, else its own.
    size_t EffectiveSight(const GunType& type) {
        const size_t saved = Of(type).sight;
        return Available(type.sights[saved], type.bloc) ? saved : type.stockSight;
    }

    void Load() {
        for (size_t i = 0; i < GunTypes::kTypeCount; ++i) {
            const GunType& type = GunTypes::At(i);
            Cached& cached = g_cache[i];
            cached.suppressor = GunTypes::TakesSuppressor(type) && Saved(type, "Suppressor") != 0;
            cached.laser = GunTypes::TakesLaser(type) && Saved(type, "Laser") != 0;
            cached.sight = type.sightCount > 0 ? SightIndex(type) : 0;
        }
    }

    // The gun in hand, its type, the index of its mode and how far its can reaches, read on the game
    // thread and by the muzzle flash, which runs there too.
    std::atomic<const void*> g_weapon{nullptr};
    const GunType* g_type = nullptr;
    std::atomic<int> g_mode{0};
    std::atomic<float> g_reach{0.0f};

    // The type of the gun in hand when `weapon` is it and the mod knows the type, else null.
    const GunType* Current(void* weapon) { return weapon == g_weapon ? g_type : nullptr; }
}

namespace WeaponCustomization::Setup {

void Refresh(bool resumed) {
    void* entity = Player::Entity();
    if (!g_loaded || resumed || entity != g_entity) {
        g_loaded = true;
        g_entity = entity;
        Load();
    }
}

void Equip(void* weapon) {
    g_weapon = nullptr;
    g_type = weapon != nullptr ? GunTypes::TypeOf(Player::ArchetypeOf(weapon)) : nullptr;
    Load();
    const int32_t mode = g_type != nullptr ? Saved(*g_type, "FireMode") : 0;
    g_mode = mode > 0 && mode < (g_type != nullptr ? g_type->modes : 0) ? mode : 0;
    float reach = 0.0f;
    if (g_type != nullptr && GunTypes::TakesSuppressor(*g_type)) {
        const FCSE_EntityDataAPI* data = FCSE::ApiPointer()->EntityData;
        if (void* entity = data->EntityOf(weapon)) {
            data->GetFloat(entity, kSuppressorReach, &reach);
        }
    }
    g_reach = reach;
    g_weapon = weapon;
}

const void* Weapon() { return g_weapon; }

bool ReadOwned() {
    const uint8_t* wallet = Dunia::CEconomyComponent::Wallet(Player::Entity());
    if (wallet == nullptr) {
        return false;
    }
    uint32_t owned = 0;
    for (size_t bit = 0; bit < std::size(kItems); ++bit) {
        if (Dunia::CEconomyComponent::IsBought(wallet, kItems[bit])) {
            owned |= 1u << bit;
        }
    }
    return g_owned.exchange(owned) != owned;
}

int Keys(const GunTypes::GunType& type) {
    int keys = 0;
    if (GunTypes::TakesSuppressor(type) && Owned(kSuppressor, type.bloc)) {
        keys |= kKeySuppressor;
    }
    if (GunTypes::TakesLaser(type) && Owned(kLaser, type.bloc)) {
        keys |= kKeyLaser;
    }
    if (AvailableSights(type) >= 2) {
        keys |= kKeySight;
    }
    return keys;
}

bool CycleSight(void* weapon) {
    const GunType* type = Current(weapon);
    if (type == nullptr || AvailableSights(*type) < 2) {
        return false;
    }
    size_t next = EffectiveSight(*type);
    do {
        next = (next + 1) % type->sightCount;
    } while (!Available(type->sights[next], type->bloc));
    Of(*type).sight = next;
    Save(*type, "Sight", static_cast<int32_t>(next) + 1);
    return true;
}

bool CycleMode(void* weapon) {
    const GunType* type = Current(weapon);
    if (type == nullptr || type->modes < 2) {
        return false;
    }
    g_mode = (g_mode + 1) % type->modes;
    Save(*type, "FireMode", g_mode);
    return true;
}

bool ToggleSuppressor(void* weapon) {
    const GunType* type = Current(weapon);
    if (type == nullptr || !(Keys(*type) & kKeySuppressor)) {
        return false;
    }
    Cached& cached = Of(*type);
    cached.suppressor = !cached.suppressor;
    Save(*type, "Suppressor", cached.suppressor);
    return true;
}

bool ToggleLaser(void* weapon) {
    const GunType* type = Current(weapon);
    if (type == nullptr || !(Keys(*type) & kKeyLaser)) {
        return false;
    }
    Cached& cached = Of(*type);
    cached.laser = !cached.laser;
    Save(*type, "Laser", cached.laser);
    return true;
}

const GunTypes::GunType* Type() { return g_type; }

int Burst() { return g_type->bursts[g_mode]; }

bool SuppressorOn(const GunTypes::GunType& type) {
    return Of(type).suppressor && Owned(kSuppressor, type.bloc);
}

bool LaserOn(const GunTypes::GunType& type) { return Of(type).laser && Owned(kLaser, type.bloc); }

GunTypes::Sight SightOf(const GunTypes::GunType& type) {
    return type.sightCount > 0 ? type.sights[EffectiveSight(type)] : GunTypes::Sight::Irons;
}

float MuzzleReach(const void* weapon) {
    return weapon == g_weapon && g_type != nullptr && SuppressorOn(*g_type) ? g_reach.load() : 0.0f;
}

}
