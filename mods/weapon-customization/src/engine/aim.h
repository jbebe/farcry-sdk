// What a gun and the player's pawn hold that decides how the gun is aimed: the scope picture's flag,
// the eye's place down the sights, and the field of view and the raise time of the sights.
#pragma once

#include <cstdint>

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

// Sets the field of view the player's sights ease to, in the player's pawn data (Player::PawnData, not
// null); equipping a gun sets it from the gun's own.
void SetSightsFieldOfView(uint8_t* pawnData, float radians);

// The seconds the sights take to come up, of `weapon` or of the weapon archetype `archetype`; 0 when not known.
float TransitionTime(const void* weapon);
float TransitionTime(const char* archetype);

// Sets the seconds the player's sights take to come up, in the player's pawn data; equipping a gun sets it
// from the gun's own.
void SetSightsTransitionTime(uint8_t* pawnData, float seconds);

}
