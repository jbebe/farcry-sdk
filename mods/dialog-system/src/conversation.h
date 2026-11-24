// Conversation mode: the view held on the NPC, the choice list, and the mouse moving through it.
#pragma once

namespace DialogSystem::Conversation {

// Registers the Lua functions the Domino nodes call and hooks what they need. False, and logged,
// when the game could not be hooked.
bool Install();

// Once a frame on the game thread.
void Tick(float seconds);

}
