// The world's unloading, which frees every entity of it, a save loaded over it among them: what was
// kept of the gun in hand has to be let go then, as a new one can come at the same address.
#pragma once

namespace AimingOverhaul::WorldUnload {

using UnloadFn = void (*)();

// Calls `unload` on the game thread just before CXGame::UnloadWorld runs. False, and logged, when it
// cannot be hooked.
bool Install(UnloadFn unload);

}
