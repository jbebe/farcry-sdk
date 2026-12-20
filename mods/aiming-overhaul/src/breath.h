// Holding the breath while aiming a gun that needs it: sprint held down its scope steadies the sway
// for a few seconds, then the hands shake harder until it is let go, and the player is winded for a
// while after.
#pragma once

#include <cstdint>

namespace AimingOverhaul::Breath {

// Follows the sprint signals.
void OnSignal(uint32_t signal);

// Reads whether the weapon now in hand, or null, asks in its entity data for the breath to be held.
// Call each time the weapon changes.
void FollowWeapon(uint8_t* weapon);

// Whether the weapon in hand's breath can be held, its scope swaying harder for it.
bool Needed();

// Once a frame, with whether the player is down the sights or a scope and how much stamina they
// have left, from nought to one, which decides how hard the breath is drawn and let out.
void Update(float seconds, bool aiming, float stamina);

// How much of the sway is left: below one while held, above it once the breath runs out or after.
float Steadiness();

// Whether a breath is held in now, which settles the breathing cycle into its rest and keeps it there.
bool Held();
// Once a frame: whether the player is aimed down iron sights alone, no scope or holo, where the
// sprint action focuses.
void SetIrons(bool aimed);

// A shot is fired: while the sprint action is held down the iron sights it ends the focus, which does
// not begin again until the sprint action is let go and pressed anew. Down a scope it changes nothing.
void OnShot();

// Lets the focus go at once, as a load or leaving the gun does.
void Reset();

// How far focused down the iron sights, nought to one, easing in over the focus time and out in half a
// second; and how many times the aim's magnification the view is narrowed by it.
float Focus();
float FocusMagnification();

// Whether sprint, pressed down the sights, holds the breath instead of sprinting: with the hold on,
// and the weapon in hand needing it or the iron sights focusing.
bool HoldsSprint();

void SetEnabled(bool enabled);
void SetFocusEnabled(bool enabled);

}
