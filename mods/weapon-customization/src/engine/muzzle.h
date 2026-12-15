// Where a gun's muzzle flash spawns.
#pragma once

namespace WeaponCustomization::Muzzle {

// How far along the muzzle bone's forward axis to spawn the flash of the gun `weapon`, in metres: 0
// to leave it at the muzzle. Called for every flash any gun makes.
using ReachFn = float (*)(const void* weapon);

// Logged when a call cannot be hooked; the flash is then left at the muzzle.
void Install(ReachFn reachFor);

}
