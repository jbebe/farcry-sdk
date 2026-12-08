// The watch worn on the left forearm, whose hands show the game's clock.
#pragma once

namespace Wristwatch::Worn {

// False, and logged, when this build lacks what the worn watch needs.
bool Install();

// Spawns, binds and sets the watch's hands; called every frame after Raise::Tick.
void Tick(float seconds);

// Lets go of the watch with no engine call, as its world is unloaded.
void Forget();

}
