// The end of the engine's frame, as somewhere to run code once a frame on the game thread.
#pragma once

namespace DialogSystem::Frame {

using TickFn = void (*)(float seconds);

// Calls `tick` at the end of every CXGame::Update with the seconds since the last one. False, and
// logged, when it cannot be hooked.
bool Install(TickFn tick);

}
