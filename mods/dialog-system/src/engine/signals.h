// Action map signals, seen before the player's listener gets them.
#pragma once

#include <cstdint>

namespace DialogSystem::Signals {

// Called with each signal's id (the CRC-32 of its name), its up to three values and how many it has.
// Returning true takes the signal, so the player never sees it.
using HandlerFn = bool (*)(uint32_t id, const float* values, uint32_t count);

// False, and logged, when the listener was not found in this build.
bool Install(HandlerFn handler);

}
