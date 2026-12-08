// CReinforcementSystem turning a ghost patrol into a real one, and CGhostManager's groups.
#pragma once

namespace OutpostOverhaul::Ghost {

// Hooks CreateGhostScenario so a patrol Patrols::OnFoot picks spawns walking. False, and logged, when
// it or anything the walkers need was not found.
bool Install();

}
