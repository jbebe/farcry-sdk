// Playing a sound event by id through the game's sound system.
#pragma once

#include <cstdint>

namespace WeaponCustomization::Sound {

// Requests the bank of sound `id` and keeps it loaded, as a play never loads its own. Once per id.
void Hold(uint32_t id);

void Play(uint32_t id, int32_t type);

}
