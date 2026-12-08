// The game's sound system and its mix presets.
#pragma once

#include <cstdint>

namespace Wristwatch::Sound {

// False, and logged, when this build lacks the sound system or the mixing manager.
bool Install();

// Plays a sound event by id, of a sound type.
void Play(uint32_t id, int32_t type);
// Applies and removes a mix preset by its name's hash.
void ApplyPreset(uint32_t preset);
void RemovePreset(uint32_t preset);

}
