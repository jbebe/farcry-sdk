// The player's protection while the day's clock runs fast: ignored by the AI, and unhurt.
#pragma once

namespace Wristwatch::Protect {

// False, and logged, when this build lacks the game profile or the clock.
bool Install();

// Once a frame, after the skip.
void Tick();

// Puts the profile back as it was, as the world is unloaded.
void Forget();

}
