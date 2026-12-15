// What the engine adds to a gun's iron sights, taken off while the plugin draws a scope on the
// player's gun and left alone otherwise: the radial blur its properties name and the random spread
// of a shot fired down them. The gun's own values stay in its data.
#pragma once

#include <cstdint>

namespace AimingOverhaul::SightEffects {

// Hooks the spread the engine picks for a shot. False, and logged, when it cannot be.
bool Install();

// Once a frame on the game thread: the weapon in hand, whether a scope the plugin draws is on it,
// and whether the weapon's data changed. The engine's effect is written only when one of the three
// changes, and a gun put away gets its own back.
void Follow(uint8_t* weapon, bool scopeDrawn, bool dataChanged);

// Game thread, as the world unloads and frees the gun's properties: they are let go unwritten.
void Forget();

}
