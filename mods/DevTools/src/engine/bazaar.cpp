// Buying from the arms dealer without its screen. What the calls do is in
// docs/docs/engine-internals/cheat-flags-and-economy.md.
#include "engine/bazaar.h"

#include "commands/accessories.h"
#include "dunia/economy.h"
#include "dunia/game.h"
#include "dunia/memory.h"
#include "engine/player.h"
#include "fcse_api.h"

#include <cstdint>

namespace {
    using Dunia::EngineString;
    using Dunia::Field;

    // The shop's three lists, each a pointer and a count, and their records.
    constexpr ptrdiff_t kLists = 0x84;
    constexpr ptrdiff_t kListStride = 0x0C;
    constexpr ptrdiff_t kListCount = 0x04;
    constexpr int kListsKept = 3;
    constexpr ptrdiff_t kRecordSize = 0xDC;
    constexpr ptrdiff_t kRecordName = 0x04;

    // CEconomyComponent's record of a purchase: the name goes on the bought list and the
    // "bought_item" signal is raised with it.
    using AddBoughtFn = void(__fastcall*)(void* wallet, void* unused, const EngineString<char>* name);
    FCSE::Relocation<AddBoughtFn> g_addBought{FCSE::Uplay(0x0066BB60)};

    // The shop's service id, built when its name is still unset.
    using BuildNameFn = void*(__cdecl*)();
    FCSE::Relocation<BuildNameFn> g_buildName{FCSE::Uplay(0x0066B490)};
    FCSE::Relocation<const uint32_t*> g_name{FCSE::Uplay(0x01649FC8)};
    FCSE::Relocation<const uint32_t*> g_serviceId{FCSE::Uplay(0x01649FD8)};

    uint8_t* Shop() {
        if (!g_buildName || !g_name || !g_serviceId) {
            return nullptr;
        }
        if (*g_name.get() == 0) {
            g_buildName();
        }
        return static_cast<uint8_t*>(Dunia::CGameModeManager::Service(g_serviceId.get()));
    }

    // The shop's record named `name` in any of its lists, or null.
    const uint8_t* Listed(const uint8_t* shop, std::string_view name) {
        for (int list = 0; list < kListsKept; ++list) {
            const auto* records = Field<const uint8_t*>(shop, kLists + list * kListStride);
            const auto count = Field<uint32_t>(shop, kLists + list * kListStride + kListCount);
            for (uint32_t at = 0; at < count; ++at) {
                const uint8_t* record = records + at * kRecordSize;
                const auto& listed = Field<const EngineString<char>>(record, kRecordName);
                if (std::string_view(listed.Text(), listed.length) == name) {
                    return record;
                }
            }
        }
        return nullptr;
    }
}

namespace DevTools::Bazaar {

std::string Buy(std::string_view name) {
    if (!g_addBought) {
        return "this build's purchase record was not found";
    }

    uint8_t* wallet = Dunia::CEconomyComponent::Wallet(Player::Entity());
    if (wallet == nullptr) {
        return "there is no player with a wallet";
    }

    const uint8_t* shop = Shop();
    if (shop == nullptr) {
        return "the arms dealer's shop is not up in this game mode";
    }

    const uint8_t* record = Listed(shop, name);
    if (record == nullptr) {
        return std::string(name) + " is not an item the arms dealer lists";
    }
    if (Dunia::CEconomyComponent::IsBought(wallet, name)) {
        return std::string(name) + " is already bought";
    }

    g_addBought(wallet, nullptr, &Field<const EngineString<char>>(record, kRecordName));
    return "";
}

std::string BuyAccessories() {
    const uint8_t* wallet = Dunia::CEconomyComponent::Wallet(Player::Entity());
    for (const char* item : Accessories::All()) {
        if (wallet != nullptr && Dunia::CEconomyComponent::IsBought(wallet, item)) {
            continue;
        }
        if (std::string refused = Buy(item); !refused.empty()) {
            return refused;
        }
    }
    return "";
}

}
