// The Weapon customization key and the frame that applies the setup: a tap cycles the fire mode of the
// gun in hand, a hold of two seconds opens the selector whose number keys fit its suppressor, laser
// and sight.
#pragma once

namespace WeaponCustomization {

// Hooks the frame, the key's signals, the parts and the muzzle flash. False, and logged, when the
// player or the frame cannot be hooked; a part left out is logged and the rest works.
bool Install();

}
