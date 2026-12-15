// The game's signal dispatcher: every action-map signal the player's bindings send.
#pragma once

#include <cstdint>

namespace WeaponCustomization::Input {

// Called with each signal's id, the CRC32 of its name in the action map; the id it returns is the
// one the game goes on to handle.
using SignalFn = uint32_t (*)(uint32_t signal);

// Logged when the dispatcher can't be hooked.
void Install(SignalFn onSignal);

}
