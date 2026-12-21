// Which model parts of a gun are drawn: the managed parts of gun_types.h, on every gun in the
// game, set to the player's choice on the player's guns and to their default elsewhere.
#pragma once

namespace WeaponCustomization::Parts {

// Hooks the engine's part visibility. False, and logged, when it cannot be hooked.
bool Install();

// Once a frame: finds the guns the player carries and sets their parts, all of them again when `rebuild`,
// as when what the player has bought changed.
void Refresh(bool rebuild);

// Sets the parts of `weapon`, a CWeapon, again, after its setup changed.
void Reapply(void* weapon);

}
