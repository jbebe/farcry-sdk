// What a gun's fire strategy reads from its properties. Every gun of an archetype shares one
// properties object, so the player's gun is pointed at a copy of its own.
#pragma once

namespace WeaponCustomization::Properties {

// Points the fire strategy of `weapon`, a CWeapon, at properties with `burst` as the burst length and,
// when `donor` is not null (a static string such as "weapons.Primary.MP5"), that archetype's fire
// sounds and muzzle stims. Cheap to call every frame; a donor the game lacks is logged once.
void Use(void* weapon, int burst, const char* donor);

}
