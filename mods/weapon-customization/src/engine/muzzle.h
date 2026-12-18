// Whether a gun's muzzle flash spawns.
#pragma once

namespace WeaponCustomization::Muzzle {

// Whether the flash of the gun `weapon` is hidden by a suppressor. Called for every flash any gun makes.
using SuppressedFn = bool (*)(const void* weapon);

// Logged when the flash cannot be hooked; the flash is then always spawned.
void Install(SuppressedFn suppressed);

}
