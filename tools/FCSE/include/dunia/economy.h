// The player's wallet: CEconomyComponent, its diamonds and the names of what the arms dealer sold.
#pragma once

#include "dunia/entity.h"
#include "dunia/memory.h"
#include "fcse_api.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace Dunia::CEconomyComponent {

inline constexpr uint32_t kClassId = FCSE::Crc32("CEconomyComponent");

inline constexpr ptrdiff_t kDiamondCount = 0x10;
// The names bought, an array of engine std::strings, and how many.
inline constexpr ptrdiff_t kBoughtNames = 0x14;
inline constexpr ptrdiff_t kBoughtCount = 0x18;

// The wallet of the player `entity`, or null.
inline uint8_t* Wallet(void* entity) {
    return CEntity::Component(entity, kClassId);
}

// Whether the wallet has bought the arms dealer's item `name`.
inline bool IsBought(const void* wallet, std::string_view name) {
    if (wallet == nullptr) {
        return false;
    }
    const auto* bought = Field<const EngineString<char>*>(wallet, kBoughtNames);
    const auto count = Field<uint32_t>(wallet, kBoughtCount);
    return std::any_of(bought, bought + count, [&](const EngineString<char>& each) {
        return std::string_view(each.Text(), each.length) == name;
    });
}

}
