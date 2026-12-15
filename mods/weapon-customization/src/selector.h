// The accessory selector: opened by holding the Weapon customization key, it takes the keyboard's
// number keys 1 to 3 for itself until something else the player does closes it.
#pragma once

#include <cstdint>

namespace WeaponCustomization::Selector {

void Open();
void Close();
bool IsOpen();

// Once a frame on the game thread: the number, 1 to 3, of the number key just pressed while it is
// open and the game's window has the focus, or 0. The keys are the keyboard's own, whatever the
// player bound to them.
int TakeChoice();

// Passes a game signal through the selector: while it is open, every weapon slot's signal becomes one
// no listener knows, so no number key switches the gun, and a signal that closes it closes it and is
// swallowed the same way. Returns the signal id the game should handle.
uint32_t Filter(uint32_t signal);

}
