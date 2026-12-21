// The armory's pickups are the weapon pickups with a respawn time above 0, which the engine itself tests to
// tell a purchase from a gun found: CPickupWeapon::Pick sends its purchase event on it.
#include "engine/pickup.h"

#include "dunia/inventory.h"
#include "engine/player.h"
#include "fcse_api.h"

#include <array>

namespace {
    // A pickup's respawn time, a float.
    constexpr ptrdiff_t kRespawnTime = 0x1C;

    // CPickupWeapon::Pick: the pickup, the picker's entity proxy and whether the gun is only added. True when it
    // took the gun. RET 8.
    using PickFn = bool(__fastcall*)(uint8_t* pickup, void* unused, void* picker, bool addOnly);
    FCSE::Relocation<PickFn> g_pick{FCSE::Uplay(0x00099E90)};
    PickFn g_original = nullptr;

    WeaponCustomization::Pickup::BareFn g_bare = nullptr;
    WeaponCustomization::Pickup::PickedFn g_picked = nullptr;

    struct Carried {
        std::array<const uint8_t*, 16> guns{};
        size_t count = 0;

        bool Has(const uint8_t* weapon) const {
            for (size_t i = 0; i < count; ++i) {
                if (guns[i] == weapon) {
                    return true;
                }
            }
            return false;
        }
    };

    Carried CarriedNow() {
        Carried carried;
        if (const uint8_t* inventory = WeaponCustomization::Player::Inventory()) {
            Dunia::CInventory::ForEachWeapon(inventory, [&](uint8_t* weapon) {
                if (carried.count < carried.guns.size()) {
                    carried.guns[carried.count++] = weapon;
                }
            });
        }
        return carried;
    }

    bool __fastcall PickDetour(uint8_t* pickup, void* unused, void* picker, bool addOnly) {
        namespace Player = WeaponCustomization::Player;
        void* player = Player::Entity();
        const bool byPlayer = player != nullptr && Dunia::CEntityProxy::EntityOf(picker) == player;
        const bool armory = byPlayer && Dunia::Field<float>(pickup, kRespawnTime) > 0.0f;
        const Carried before = armory ? CarriedNow() : Carried();
        const bool picked = g_original(pickup, unused, picker, addOnly);
        if (armory) {
            const Carried after = CarriedNow();
            for (size_t i = 0; i < after.count; ++i) {
                if (!before.Has(after.guns[i])) {
                    g_bare(const_cast<uint8_t*>(after.guns[i]));
                }
            }
        }
        if (byPlayer) {
            g_picked();
        }
        return picked;
    }
}

namespace WeaponCustomization::Pickup {

void Install(BareFn bare, PickedFn picked) {
    g_bare = bare;
    g_picked = picked;
    if (!g_pick || !FCSE::ApiPointer()->Hook(reinterpret_cast<void*>(g_pick.address()),
                                              reinterpret_cast<void*>(&PickDetour),
                                              reinterpret_cast<void**>(&g_original))) {
        FCSE::Logf("pickup: the weapon pickup could not be hooked - the armory's guns come as found");
    }
}

}
