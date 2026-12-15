// The game's idle animation for a pawn standing still with a gun, the cycle breaker, which a plugin
// can hold off for the player. See docs/docs/engine-internals/first-person-aiming.md, "The idle
// animation".
#pragma once

namespace AimingOverhaul::IdleBreaker {

using HeldFn = bool (*)();

// Hooks the pawns' idle countdown; while `held` says so, the player's never runs out and one already
// playing is stopped. False, and logged, when it cannot be hooked.
bool Install(HeldFn held);

}
