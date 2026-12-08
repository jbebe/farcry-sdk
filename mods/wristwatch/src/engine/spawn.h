// Entities spawned from an archetype and removed again.
#pragma once

#include <cstdint>

namespace Wristwatch::Spawn {

// False, and logged, when this build lacks the entity system's calls.
bool Install();

// Spawns an entity of the archetype named, in the mission's default layer. The handle it returns holds the entity
// in its +0xC, null while the entity loads; null where the engine refused.
uint8_t* Archetype(const char* name);
// Removes a spawned entity from the world.
void Remove(uint8_t* entity);

}
