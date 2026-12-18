// The game's main HUD, CFCXMainHudUI, and the Magma calls that show its elements.
#pragma once

namespace WeaponCustomization::MainHud {

// False, and logged, when this build lacks the HUD's registry slot or the Magma calls.
bool Install();

// What a reload press writes to the HUD: its ammo, health, syringe and grenade groups come up and fade out
// again on their own. Does nothing while there is no HUD.
void ShowAsReload();

}
