// The weapon panel's bullet icon, which shows the gun in hand's fire mode: four bullets for full auto,
// three for a burst, one for a round a pull.
#pragma once

namespace WeaponCustomization::Hud {

// Once a frame on the game thread: shows the icon for `weapon`, the gun in hand, and the stock four bullets
// for null. Does nothing while the HUD's package is not loaded.
void Follow(void* weapon);

// As the world unloads: the HUD's package can be made again where it was, so the next Follow sets the icon
// anew.
void Forget();

}
