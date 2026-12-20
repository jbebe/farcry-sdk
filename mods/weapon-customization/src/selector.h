// The accessory selector: opened by the reload control held, it takes the keyboard's number keys 1 to 3
// for itself until something else the player does closes it.
#pragma once

#include "fcse_api.h"

#include <cstdint>

namespace WeaponCustomization::Selector {

// A signal no listener knows, which a signal the mod takes for itself becomes.
inline constexpr uint32_t kTaken = FCSE::Crc32("WeaponCustomization.Taken");

// Listens on the channel "weaponcustomization" for "key 1" to "key 3", a number key pressed by a
// scripted run (DevTools' `send`); logged when it cannot.
void Install();

void Open();
void Close();
bool IsOpen();

// Once a frame on the game thread: the number, 1 to 3, of the number key just pressed while it is
// open and the game's window has the focus, or sent on the channel, or 0. The keys are the
// keyboard's own, whatever the player bound to them.
int TakeChoice();

// Passes a game signal through the selector: while it is open, every weapon slot's signal becomes one
// no listener knows, so no number key switches the gun, and a signal that closes it closes it and is
// swallowed the same way, except those that do their own work as well (reloading, healing, a grenade).
// Returns the signal id the game should handle.
uint32_t Filter(uint32_t signal);

}
