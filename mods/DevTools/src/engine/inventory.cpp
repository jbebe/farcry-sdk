// The player's guns, at the addresses of Steam's Dunia.dll. What each call does is in
// docs/docs/engine-internals/cheat-flags-and-economy.md.
#include "engine/inventory.h"

#include "dunia/inventory.h"
#include "dunia/player.h"
#include "engine/entity.h"
#include "engine/game_thread.h"
#include "engine/player.h"
#include "fcse_api.h"

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <mutex>
#include <utility>

namespace {
    namespace CInventoryViewPawn = Dunia::CInventoryViewPawn;
    namespace CWeapon = Dunia::CWeapon;
    using Dunia::Field;
    namespace SWeaponImpl = Dunia::SWeaponImpl;
    using DevTools::Inventory::Held;

    using SetAmmoFn = void(__fastcall*)(void* view, void* unused, const uint32_t* ammoType, int rounds);
    using RoundsFn = int(__fastcall*)(void* gun, void* unused);
    using SetRoundsFn = void(__fastcall*)(void* gun, void* unused, int rounds);
    using SetReliabilityFn = void(__fastcall*)(void* gun, void* unused, float reliability);

    FCSE::Relocation<SetAmmoFn> g_setAmmo{FCSE::Uplay(0x00125F70)};
    FCSE::Relocation<RoundsFn> g_getMaxAmmo{FCSE::Uplay(0x0012F820)};
    FCSE::Relocation<RoundsFn> g_getMaxAmmoInClip{FCSE::Uplay(0x0012F830)};
    FCSE::Relocation<SetRoundsFn> g_setAmmoInClip{FCSE::Uplay(0x0012E960)};

    constexpr ptrdiff_t kInventoryLocked = 0x50;
    // The jams left to clear; CWeapon::IsJammed is this above nought.
    constexpr ptrdiff_t kStateJams = 0x18;
    constexpr ptrdiff_t kPropertiesAmmoType = 0x88;
    constexpr ptrdiff_t kPropertiesUsesClips = 0xA4;
    constexpr size_t kSetReliabilitySlot = 0xBC / sizeof(void*);

    bool g_ready = false;

    std::mutex g_lock;
    std::string g_result;
    Held g_held;
    std::atomic<bool> g_lookQueued{false};

    void Report(const std::string& result) {
        FCSE::Logf("inventory: %s", result.c_str());
        std::lock_guard<std::mutex> held(g_lock);
        g_result = result;
    }

    std::string NameOf(void* gun) {
        return DevTools::Entity::Name(FCSE::ApiPointer()->EntityData->EntityOf(gun));
    }

    uint8_t* PlayerView() {
        void* pawn = DevTools::Player::Pawn();
        return pawn != nullptr ? Dunia::CPawn::GetInventoryView(pawn) : nullptr;
    }

    uint8_t* GunInHand(uint8_t* view) {
        return view != nullptr ? CInventoryViewPawn::GetEquippedWeapon(view, nullptr) : nullptr;
    }

    const void* StateOf(void* gun) { return Field<const void*>(gun, CWeapon::kImplementation); }

    const uint8_t* PropertiesOf(void* gun) { return Field<const uint8_t*>(StateOf(gun), SWeaponImpl::kProperties); }

    const uint32_t* AmmoTypeOf(void* gun) {
        return reinterpret_cast<const uint32_t*>(PropertiesOf(gun) + kPropertiesAmmoType);
    }

    // A gun without clips keeps its rounds in the magazine alone, so it has no spare to add.
    int CapacityOf(void* gun) {
        const int magazine = g_getMaxAmmoInClip(gun, nullptr);
        return Field<bool>(PropertiesOf(gun), kPropertiesUsesClips) ? magazine + g_getMaxAmmo(gun, nullptr) : magazine;
    }

    void SetHealthOf(void* gun, float percent) {
        const float most = Field<float>(StateOf(gun), SWeaponImpl::kMaxReliability);
        Dunia::Slot<SetReliabilityFn>(gun, kSetReliabilitySlot)(gun, nullptr, most * percent / 100.0f);
    }

    // For the gun in hand, which has already loaded what it remembers.
    void SetRoundsOf(uint8_t* view, uint8_t* gun, int rounds) {
        rounds = std::clamp(rounds, 0, CapacityOf(gun));
        const int magazine = std::min(rounds, g_getMaxAmmoInClip(gun, nullptr));
        g_setAmmoInClip(gun, nullptr, magazine);
        g_setAmmo(view, nullptr, AmmoTypeOf(gun), rounds - magazine);
    }

    // False when the gun did not come to hand, which Report has said why.
    bool Hand(const std::string& archetype, uint32_t category) {
        uint8_t* view = PlayerView();
        if (view == nullptr) {
            Report("no player to give " + archetype + " to");
            return false;
        }
        uint8_t* inventory = Field<uint8_t*>(view, CInventoryViewPawn::kInventory);

        uint8_t* gun = CInventoryViewPawn::GetWeaponFromCategory(inventory, nullptr, &category);
        while (gun != nullptr && NameOf(gun) != archetype) {
            CInventoryViewPawn::DropWeapon(inventory, nullptr, gun, 0);
            uint8_t* next = CInventoryViewPawn::GetWeaponFromCategory(inventory, nullptr, &category);
            // The engine refuses a drop while the player is on a mounted gun.
            if (next == gun) {
                Report("the player cannot drop the " + NameOf(gun) + " right now");
                return false;
            }
            gun = next;
        }
        if (gun == nullptr) {
            if (!CInventoryViewPawn::AddWeapon(inventory, nullptr, archetype.c_str())) {
                Report("this world's library has no " + archetype);
                return false;
            }
            gun = CInventoryViewPawn::GetWeaponFromCategory(inventory, nullptr, &category);
            if (gun == nullptr) {
                Report(archetype + " was added, but this game's data puts it in another class");
                return false;
            }
        }

        SetHealthOf(gun, 100.0f);
        if (GunInHand(view) == gun) {
            SetRoundsOf(view, gun, CapacityOf(gun));
        } else {
            // Drawing loads what the gun remembers, or for a gun without clips its whole pool.
            CWeapon::SetRememberedAmmoInClip(gun, nullptr, g_getMaxAmmoInClip(gun, nullptr));
            g_setAmmo(view, nullptr, AmmoTypeOf(gun), g_getMaxAmmo(gun, nullptr));
        }
        if (!Field<bool>(inventory, kInventoryLocked)) {
            CInventoryViewPawn::ForceSelectWeapon(inventory, nullptr, &category);
        }
        Report(archetype + ": full and new");
        return true;
    }

    void Look() {
        g_lookQueued = false;
        Held held;
        uint8_t* view = PlayerView();
        if (uint8_t* gun = GunInHand(view)) {
            const void* state = StateOf(gun);
            held.name = NameOf(gun);
            held.magazine = CWeapon::GetAmmoInClip(gun, nullptr);
            held.spare = CInventoryViewPawn::GetAmmo(view, nullptr, AmmoTypeOf(gun));
            held.capacity = CapacityOf(gun);
            held.reliability = Field<float>(state, SWeaponImpl::kReliability);
            held.maxReliability = Field<float>(state, SWeaponImpl::kMaxReliability);
            held.health = held.maxReliability > 0.0f ? held.reliability / held.maxReliability * 100.0f : 0.0f;
            held.jammed = Field<int32_t>(state, kStateJams) > 0;
        }
        std::lock_guard<std::mutex> locked(g_lock);
        g_held = std::move(held);
    }

    template <class Job>
    void PostToGunInHand(Job job) {
        if (g_ready) {
            DevTools::GameThread::Post([job] {
                uint8_t* view = PlayerView();
                if (uint8_t* gun = GunInHand(view)) {
                    job(view, gun);
                }
            });
        }
    }
}

namespace DevTools::Inventory {

void Install() {
    g_ready = CInventoryViewPawn::GetWeaponFromCategory && CInventoryViewPawn::DropWeapon &&
              CInventoryViewPawn::AddWeapon && CInventoryViewPawn::ForceSelectWeapon &&
              CInventoryViewPawn::GetEquippedWeapon && CInventoryViewPawn::GetAmmo && g_setAmmo &&
              g_getMaxAmmo && g_getMaxAmmoInClip && CWeapon::GetAmmoInClip && g_setAmmoInClip &&
              CWeapon::SetRememberedAmmoInClip;
    if (!g_ready) {
        Report("not everything needed to give a gun was found in this build");
    }
}

void Give(const char* archetype, const char* category) {
    if (g_ready) {
        GameThread::Post([name = std::string(archetype), id = FCSE::Crc32(category)] { Hand(name, id); });
    }
}

bool GiveNow(const char* archetype, const char* category) {
    return g_ready && Hand(archetype, FCSE::Crc32(category));
}

void SetRounds(int rounds) {
    PostToGunInHand([rounds](uint8_t* view, uint8_t* gun) { SetRoundsOf(view, gun, rounds); });
}

void SetHealth(float percent) {
    PostToGunInHand([percent](uint8_t*, uint8_t* gun) { SetHealthOf(gun, percent); });
}

Held InHand() {
    if (g_ready && !g_lookQueued.exchange(true)) {
        GameThread::Post(Look);
    }
    std::lock_guard<std::mutex> held(g_lock);
    return g_held;
}

Held InHandNow() {
    if (g_ready) {
        Look();
    }
    std::lock_guard<std::mutex> held(g_lock);
    return g_held;
}

std::string LastResult() {
    std::lock_guard<std::mutex> held(g_lock);
    return g_result;
}

}
