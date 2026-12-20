// The reload and fire mode signals and the frame that applies the setup: reload held 0.4 s opens the
// selector whose number keys fit the suppressor, laser and sight bought for the gun in hand, and the fire
// mode control cycles its fire mode.
#pragma once

namespace WeaponCustomization {

// Hooks the frame, the reload and fire mode signals, the parts and the muzzle flash. False, and logged, when
// the player or the frame cannot be hooked; a part left out is logged and the rest works.
bool Install();

}
