// The sound system: one of the mod's own sound events played in the world. See
// docs/docs/file-formats/spk.md#what-loads-the-child-bank-depload.
#pragma once

#include <cstdint>

namespace OutpostOverhaul::Sound {

// Logs when this build lacks the sound system's calls; nothing then loads or plays.
void Install();

// Has the event's bank loaded and keeps it: a play loads nothing.
void Hold(uint32_t id);

// Plays the event at `position`, three floats, as a vehicle's sound. False when the engine refused it.
bool Play(uint32_t id, const float* position);

}
