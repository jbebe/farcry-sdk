// The game's record of what is bound under an entity, written into saves and carried between worlds.
#pragma once

namespace Wristwatch::Save {

// Keeps every entity of the archetype out of that record. False, and logged, when it cannot be hooked.
bool Install(const char* archetype);

}
