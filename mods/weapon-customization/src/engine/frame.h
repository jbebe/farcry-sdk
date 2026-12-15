// The end of the engine's frame, as somewhere to run code once a frame on the game thread, and the
// world's unloading, which frees every entity in it.
#pragma once

namespace WeaponCustomization::Frame {

using TickFn = void (*)();

// Calls `tick` at the end of every CXGame::Update, and `unload` just before CXGame::UnloadWorld runs,
// as a save is loaded or the world changes. False, and logged, when the frame cannot be hooked; a
// world that cannot be hooked is only logged.
bool Install(TickFn tick, TickFn unload);

}
