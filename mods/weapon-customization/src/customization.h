// The reload and use signals and the frame that applies the setup: reload held a second cycles the fire
// mode of the gun in hand, a press of use with nothing in reach opens the selector whose number keys
// fit the suppressor, laser and sight bought for it.
#pragma once

namespace WeaponCustomization {

// Hooks the frame, the reload and use signals, the parts and the muzzle flash. False, and logged, when
// the player or the frame cannot be hooked; a part left out is logged and the rest works.
bool Install();

}
