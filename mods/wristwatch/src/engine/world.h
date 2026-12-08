// The world's unloading, which frees every entity in it.
#pragma once

namespace Wristwatch::World {

using UnloadFn = void (*)();

// Calls `onUnload` just before CXGame::UnloadWorld runs. False, and logged, when it cannot be hooked.
bool Install(UnloadFn onUnload);

}
