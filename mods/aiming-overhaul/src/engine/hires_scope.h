// The engine's swap of a weapon for its scope's sight picture, which a plugin can keep from hiding the
// gun. See docs/docs/engine-internals/first-person-aiming.md, "A scope's sight picture".
#pragma once

#include <cstdint>

namespace AimingOverhaul::HiResScope {

// Whether the swap is kept from `weapon`, a CFCXWeapon, this frame.
using KeptFn = bool (*)(const uint8_t* weapon);

// Hooks the swap; while `kept` says so, the weapon's scope state still follows the engine but its
// parts are left as they are. False, and logged, when it cannot be hooked.
bool Install(KeptFn kept);

}
