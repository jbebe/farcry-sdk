// The setup of each gun type: the fire mode, suppressor, laser and sight it is on, saved on the
// player's entity and shared by every gun of the type. The suppressor, laser, holographic sight and
// scope mounts are the arms dealer's: a gun has one only when it is saved on and bought for its bloc.
#pragma once

#include "gun_types.h"

namespace WeaponCustomization::Setup {

// The selector's number keys as bits, bit n for key n + 1.
constexpr int kKeySuppressor = 1 << 0;
constexpr int kKeyLaser = 1 << 1;
constexpr int kKeySight = 1 << 2;

// Once a frame, on the game thread: reads what the player has bought, kept while there is no wallet;
// true when that changed.
bool ReadOwned();

// The selector's keys `type` offers now, as the kKey bits.
int Keys(const GunTypes::GunType& type);

// Once a frame: reads the saved setups again when the player's entity is not the one they were read
// from, or play has `resumed` after a load, which can reuse its address.
void Refresh(bool resumed);

// Makes the gun in hand, a CWeapon or null, the one the setup is read for, and loads the saved setups.
void Equip(void* weapon);

// The gun Equip was last called with.
const void* Weapon();

// Moves the gun in hand to its next fire mode and saves it. False when its type has only one.
bool CycleMode(void* weapon);

// Fits or takes off the gun in hand's suppressor and saves it. False when its type takes none or the
// bloc's has not been bought.
bool ToggleSuppressor(void* weapon);

// Fits or takes off the gun in hand's laser and saves it. False when its type takes none or the bloc's
// has not been bought.
bool ToggleLaser(void* weapon);

// Moves the gun in hand to its next sight that can be used and saves it. False when its type has fewer
// than two.
bool CycleSight(void* weapon);

// The gun in hand's type, or null when the mod does not know it.
const GunTypes::GunType* Type();

// The burst length of the gun in hand's fire mode.
int Burst();

// Whether `type` has the suppressor on, saved and bought, for any gun of the type.
bool SuppressorOn(const GunTypes::GunType& type);

// Whether `type` has the laser on, saved and bought, for any gun of the type.
bool LaserOn(const GunTypes::GunType& type);

// The sight `type` has, for any gun of the type: the saved one when it can be used, else its stock one.
// Irons for a type with none.
GunTypes::Sight SightOf(const GunTypes::GunType& type);

// How far past the muzzle the can of `weapon` ends: 0 unless it is the gun in hand and suppressed.
float MuzzleReach(const void* weapon);

}
