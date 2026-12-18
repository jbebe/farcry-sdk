// The arms dealer's shop, CWeaponBazaar: marking one of its items bought without its screen.
#pragma once

#include <string>
#include <string_view>

namespace DevTools::Bazaar {

// Records the shop's item `name` as bought by the local player, as a purchase does and without
// spending diamonds: the wallet's list, which rides the save. Empty when it did, else why not. Game
// thread only.
std::string Buy(std::string_view name);

// Buys each of Weapon Customization's dealer items the wallet does not hold yet. Empty when all are
// held, else the first refusal. Game thread only.
std::string BuyAccessories();

}
