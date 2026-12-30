// The setup of each gun the player carries: the fire mode, suppressor, laser and sight it is on, saved
// on the gun's own entity. The suppressor, laser, holographic sight and scopes are the arms
// dealer's: a gun has one only when it is saved on and bought for its bloc. A gun with nothing saved has
// the base setup: its first fire mode, nothing fitted and its base sight, the gun's own for a gun that
// came with it and irons for a bare one, which the armory sells.
#pragma once

#include "gun_types.h"

namespace WeaponCustomization::Setup {

// The selector's number keys as bits, bit n for key n + 1.
constexpr int kKeySuppressor = 1 << 0;
constexpr int kKeyLaser = 1 << 1;
constexpr int kKeySight = 1 << 2;

// What a gun shows now: the saved setup that is bought and can be used.
struct Look {
    bool suppressor = false;
    bool laser = false;
    GunTypes::Sight sight = GunTypes::Sight::Irons;
};

// Once a frame, on the game thread: reads what the player has bought, kept while there is no wallet, and
// whether sights can be drawn; true when either changed.
bool ReadOwned();

// Whether Aiming Overhaul can draw a holo's dot and a borrowed scope's picture, true until it says
// otherwise; without them neither sight is offered. From any thread.
void SetSightsDrawn(bool drawn);

// The selector's keys the gun in hand offers now, as the kKey bits; 0 when it is not a gun the mod knows.
int Keys();

// Makes the gun in hand, a CWeapon or null, the one the setup is read for, and reads its saved setup.
void Equip(void* weapon);

// The gun Equip was last called with.
const void* Weapon();

// Has the gun in hand read again on the next frame: a new gun can take the address of the one it replaced.
void Forget();

// Moves the gun in hand to its next fire mode and saves it. False when its type has only one.
bool CycleMode(void* weapon);

// Fits or takes off the gun in hand's suppressor and saves it. False when its type takes none or the
// bloc's has not been bought.
bool ToggleSuppressor(void* weapon);

// Fits or takes off the gun in hand's laser and saves it. False when its type takes none or the bloc's
// has not been bought.
bool ToggleLaser(void* weapon);

// Moves the gun in hand to its next sight that can be used and saves it. False when it has fewer than two.
bool CycleSight(void* weapon);

// Marks `weapon`, a CWeapon, as bought bare: its base sight is irons.
void MarkBare(void* weapon);

// The saved setup of a gun or of a weapon pickup: each key's value and which keys were there.
struct Kept {
    int32_t values[5] = {};
    uint32_t present = 0;
};

// Reads the setup saved on the entity of `component`, a CWeapon or a CPickupWeapon.
Kept Keep(void* component);

// Saves `kept` on the entity of `component`; nothing for a setup with no key.
void Restore(void* component, const Kept& kept);

// The gun in hand's type, or null when the mod does not know it.
const GunTypes::GunType* Type();

// The burst length of the gun in hand's fire mode.
int Burst();

// What the gun in hand shows.
Look InHand();

// What `weapon`, a CWeapon of `type`, shows, read from its entity: on the game thread alone.
Look LookOf(const GunTypes::GunType& type, void* weapon);

// Whether `weapon` is the gun in hand with its suppressor on.
bool MuzzleSuppressed(const void* weapon);

}
