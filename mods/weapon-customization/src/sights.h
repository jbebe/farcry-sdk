// The sight and laser of the player's gun in hand: what they ask of the gun's parts, scope flag, eye
// and field of view, and the keys Aiming Overhaul reads them from.
#pragma once

namespace WeaponCustomization::Sights {

// Sets the parts, the keys and the values for the sight and laser of the gun in hand, `weapon`, a
// CWeapon, and tells Aiming Overhaul. Called when the gun changes and when its sight or laser does.
void Apply(void* weapon);

// Once a frame for the gun in hand: writes again what the engine can overwrite, the field of view
// when it equips and the eye and scope flag when the gun's state is made again.
void Follow(void* weapon);

// Drops the field of view and raise time held for the gun that was in hand, as a world unloads.
void Forget();

}
