// The cheat flags the game profile carries.
#pragma once

#include <cstdint>

namespace Wristwatch::Profile {

// False, and logged, when this build lacks the profile pointer.
bool Install();

// Whether the profile exists yet.
bool Ready();

// The AI's ignoring the player, and god mode; 0 or 1. Do nothing before the profile exists.
int32_t IgnorePlayer();
void SetIgnorePlayer(int32_t value);
int32_t GodMode();
void SetGodMode(int32_t value);

}
