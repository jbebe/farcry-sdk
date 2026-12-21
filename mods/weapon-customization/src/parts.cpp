// Which model parts of a gun are drawn. See parts.h.
#include "parts.h"

#include "dunia/inventory.h"
#include "engine/graphic.h"
#include "engine/player.h"
#include "gun_types.h"
#include "setup.h"

#include <array>
#include <atomic>

namespace {
    using namespace WeaponCustomization;

    // The graphic components of the guns the player carries, as of the last frame, each with its gun
    // type (null for a gun the mod does not know) and what the gun shows. Read from any thread, changed
    // from the game's.
    class PlayersGraphics {
    public:
        static constexpr size_t kMost = 8;

        // Whether `component` is listed; `type` and `look` get its gun type and what the gun shows.
        bool Contains(const uint8_t* component, const GunTypes::GunType** type = nullptr,
                      Setup::Look* look = nullptr) const {
            for (const Slot& slot : m_slots) {
                if (slot.component == component) {
                    if (type != nullptr) {
                        *type = slot.type;
                    }
                    if (look != nullptr) {
                        *look = {slot.suppressor, slot.laser, slot.sight};
                    }
                    return true;
                }
            }
            return false;
        }

        void Add(const uint8_t* component, const GunTypes::GunType* type, const Setup::Look& look) {
            for (Slot& slot : m_slots) {
                if (slot.component == nullptr) {
                    slot.type = type;
                    Set(slot, look);
                    slot.component = component;
                    return;
                }
            }
        }

        // Sets what the gun of `component` shows.
        void Update(const uint8_t* component, const Setup::Look& look) {
            for (Slot& slot : m_slots) {
                if (slot.component == component) {
                    Set(slot, look);
                }
            }
        }

        // The gun type listed for `component`, or null.
        const GunTypes::GunType* TypeOf(const uint8_t* component) const {
            const GunTypes::GunType* type = nullptr;
            Contains(component, &type);
            return type;
        }

        void Forget(const uint8_t* component) {
            for (Slot& slot : m_slots) {
                Clear(slot, component);
            }
        }

        // Forgets every component not among the `count` in `carried`.
        void Prune(const uint8_t* const* carried, size_t count) {
            for (Slot& slot : m_slots) {
                const uint8_t* listed = slot.component;
                bool kept = listed == nullptr;
                for (size_t i = 0; i < count && !kept; ++i) {
                    kept = carried[i] == listed;
                }
                if (!kept) {
                    Clear(slot, listed);
                }
            }
        }

    private:
        struct Slot {
            std::atomic<const uint8_t*> component{nullptr};
            std::atomic<const GunTypes::GunType*> type{nullptr};
            std::atomic<bool> suppressor{false};
            std::atomic<bool> laser{false};
            std::atomic<GunTypes::Sight> sight{GunTypes::Sight::Irons};
        };

        static void Set(Slot& slot, const Setup::Look& look) {
            slot.suppressor = look.suppressor;
            slot.laser = look.laser;
            slot.sight = look.sight;
        }

        static void Clear(Slot& slot, const uint8_t* component) {
            if (slot.component == component) {
                const uint8_t* expected = component;
                slot.component.compare_exchange_strong(expected, nullptr);
            }
        }

        std::array<Slot, kMost> m_slots;
    };

    PlayersGraphics g_players;

    bool ShownOnPlayers(const Setup::Look& look, const GunTypes::ManagedPart& part) {
        switch (part.shownOnPlayers) {
        case GunTypes::Shown::Always:
            return true;
        case GunTypes::Shown::WithSuppressor:
            return look.suppressor;
        case GunTypes::Shown::WithLaser:
            return look.laser;
        case GunTypes::Shown::WithSight:
        case GunTypes::Shown::EngineWithSight:
            return look.sight == part.sight;
        case GunTypes::Shown::WithoutScope:
            return !GunTypes::IsScope(look.sight);
        default:
            return false;
        }
    }

    // A part that is to be drawn on a player's gun is left to the engine when it is the engine's call,
    // so that a scope's sight picture still hides it.
    int Want(const uint8_t* component, uint32_t name, bool engineCall) {
        const GunTypes::ManagedPart* managed = GunTypes::Managed(name);
        if (managed == nullptr) {
            return -1;
        }
        const GunTypes::GunType* type = nullptr;
        Setup::Look look;
        if (!g_players.Contains(component, &type, &look) || type == nullptr) {
            return managed->elsewhere;
        }
        const GunTypes::ManagedPart* part = GunTypes::PartOf(*type, name);
        if (part == nullptr) {
            return managed->elsewhere;
        }
        const bool shown = ShownOnPlayers(look, *part);
        const bool engineOwned = part->shownOnPlayers == GunTypes::Shown::EngineWithSight;
        return shown && (engineCall || engineOwned) ? -1 : shown;
    }

    // A component just made is a new entity's, which a freed one's address may still be listed for.
    void Made(const uint8_t* component) { g_players.Forget(component); }
}

namespace WeaponCustomization::Parts {

bool Install() { return Graphic::Install(&Want, &Made); }

void Reapply(void* weapon) {
    if (uint8_t* component = Player::GraphicOf(weapon)) {
        if (const GunTypes::GunType* type = g_players.TypeOf(component)) {
            g_players.Update(component, Setup::LookOf(*type, weapon));
        }
        Graphic::Apply(component);
    }
}

void Refresh(bool rebuild) {
    std::array<uint8_t*, PlayersGraphics::kMost> guns{};
    std::array<const uint8_t*, PlayersGraphics::kMost> now{};
    size_t count = 0;
    if (const uint8_t* inventory = Player::Inventory()) {
        Dunia::CInventory::ForEachWeapon(inventory, [&](uint8_t* weapon) {
            uint8_t* component = Player::GraphicOf(weapon);
            if (component != nullptr && count < now.size()) {
                guns[count] = weapon;
                now[count++] = component;
            }
        });
    }
    for (size_t i = 0; i < count; ++i) {
        const bool listed = g_players.Contains(now[i]);
        if (listed && !rebuild) {
            continue;
        }
        const GunTypes::GunType* type = listed ? g_players.TypeOf(now[i]) : GunTypes::TypeOf(Player::ArchetypeOf(guns[i]));
        const Setup::Look look = type != nullptr ? Setup::LookOf(*type, guns[i]) : Setup::Look();
        if (listed) {
            g_players.Update(now[i], look);
        } else {
            g_players.Add(now[i], type, look);
        }
        Graphic::Apply(const_cast<uint8_t*>(now[i]));
    }
    g_players.Prune(now.data(), count);
}

}
