// The session: its frame, the local player, the world and the clock.
#pragma once

namespace OutpostOverhaul::Game {

using TickFn = void (*)();

// The Grey army's number, the player's.
inline constexpr int kGreyArmy = 2;

// Hooks the frame to call `tick` at the end of each one. False, and logged, when this build lacks
// anything below.
bool Install(TickFn tick);

// The local player's entity, or null outside a session.
void* PlayerEntity();

// The local player's CPawnAgent as the engine last finalized it. Compare against it; never read it.
const void* PlayerAgent();

bool Loading();

// The loaded world's name, as `world1`, or null.
const char* WorldName();

// Game time in days: the counted days plus the clock's fraction of one.
bool Days(double& days);

}
