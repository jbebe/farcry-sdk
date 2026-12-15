// Which model parts of a gun are drawn. See parts.h.
#include "parts.h"

#include "dunia/entity.h"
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
    // type (null for a gun the mod does not know). Read from any thread, changed from the game's.
    class PlayersGraphics {
    public:
        static constexpr size_t kMost = 8;

        // Whether `component` is listed; `type` gets its gun type.
        bool Contains(const uint8_t* component, const GunTypes::GunType** type = nullptr) const {
            for (const Slot& slot : m_slots) {
                if (slot.component == component) {
                    if (type != nullptr) {
                        *type = slot.type;
                    }
                    return true;
                }
            }
            return false;
        }

        void Add(const uint8_t* component, const GunTypes::GunType* type) {
            for (Slot& slot : m_slots) {
                if (slot.component == nullptr) {
                    slot.type = type;
                    slot.component = component;
                    return;
                }
            }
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
        };

        static void Clear(Slot& slot, const uint8_t* component) {
            if (slot.component == component) {
                const uint8_t* expected = component;
                slot.component.compare_exchange_strong(expected, nullptr);
            }
        }

        std::array<Slot, kMost> m_slots;
    };

    PlayersGraphics g_players;

    const GunTypes::GunType* TypeOf(const uint8_t* component) {
        return GunTypes::TypeOf(Dunia::CEntity::NameOf(Dunia::CEntityComponent::EntityOf(component)));
    }

    bool ShownOnPlayers(const GunTypes::GunType& type, const GunTypes::ManagedPart& part) {
        switch (part.shownOnPlayers) {
        case GunTypes::Shown::Always:
            return true;
        case GunTypes::Shown::WithSuppressor:
            return Setup::SuppressorOn(type);
        case GunTypes::Shown::WithLaser:
            return Setup::LaserOn(type);
        case GunTypes::Shown::WithSight:
        case GunTypes::Shown::EngineWithSight:
            return Setup::SightOf(type) == part.sight;
        case GunTypes::Shown::WithoutScope:
            return !GunTypes::IsScope(Setup::SightOf(type));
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
        if (!g_players.Contains(component, &type) || type == nullptr) {
            return managed->elsewhere;
        }
        const GunTypes::ManagedPart* part = GunTypes::PartOf(*type, name);
        if (part == nullptr) {
            return managed->elsewhere;
        }
        const bool shown = ShownOnPlayers(*type, *part);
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
        Graphic::Apply(component);
    }
}

void Refresh() {
    std::array<const uint8_t*, PlayersGraphics::kMost> now{};
    size_t count = 0;
    if (const uint8_t* inventory = Player::Inventory()) {
        Dunia::CInventory::ForEachWeapon(inventory, [&](uint8_t* weapon) {
            uint8_t* component = Player::GraphicOf(weapon);
            if (component != nullptr && count < now.size()) {
                now[count++] = component;
            }
        });
    }
    for (size_t i = 0; i < count; ++i) {
        if (!g_players.Contains(now[i])) {
            g_players.Add(now[i], TypeOf(now[i]));
            Graphic::Apply(const_cast<uint8_t*>(now[i]));
        }
    }
    g_players.Prune(now.data(), count);
}

}
