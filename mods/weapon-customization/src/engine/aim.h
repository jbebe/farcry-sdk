// What a gun and the player's pawn hold that decides how the gun is aimed: the scope picture's flag,
// the eye's place down the sights and the field of view of the sights.
#pragma once

namespace WeaponCustomization::Aim {

// Whether `weapon`, a CWeapon, may show its scope picture (bUseHiResScope).
void SetScopePicture(void* weapon, bool on);

// Puts the eye `right` metres to the right of and `rise` metres above where the weapon's stock aim has it
// while the sights are up.
void SetEye(void* weapon, float right, float rise);

// The iron-sight field of view, in radians, of `weapon`, or of the weapon archetype `archetype`
// (such as "weapons.Primary.AK47") loaded if no gun of it has been; 0 when it is not known.
float FieldOfView(const void* weapon);
float FieldOfView(const char* archetype);

// Sets the field of view the player's sights ease to; equipping a gun sets it from the gun's own.
void SetSightsFieldOfView(float radians);

}
