// Damage stims, and what a stim says about the hit.
#pragma once

#include <cstdint>

namespace DevTools::Damage {

// CEntityEventStims::selType of a melee blow, which Dunia::CEntityEventStims::Type does not name.
constexpr int kCut = 5;

// The stim's type, as the number the engine stores.
int Type(const uint8_t* stim);
int Level(const uint8_t* stim);

// The entity that caused the stim, or null, and whether it is the local player.
void* Instigator(const uint8_t* stim);
bool ByPlayer(const uint8_t* stim);

}
