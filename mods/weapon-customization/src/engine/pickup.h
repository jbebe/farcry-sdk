// The guns the player takes from pickups.
#pragma once

namespace WeaponCustomization::Pickup {

// Called with each gun, a CWeapon, the player has just taken from the armory.
using BareFn = void (*)(void* weapon);

// Called after every weapon pickup by the player.
using PickedFn = void (*)();

// Hooks the engine's weapon pickup. Logged when it cannot be hooked; no gun is then known to be the armory's.
void Install(BareFn bare, PickedFn picked);

}
