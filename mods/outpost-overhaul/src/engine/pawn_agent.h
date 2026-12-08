// CPawnAgent: a soldier finalized into his army, and whom he counts as one of it.
#pragma once

namespace OutpostOverhaul::PawnAgent {

// Hooks Finalize and the engine's tests of whether two pawns are of one army. False, and logged, when
// any of them was not found.
bool Install();

}
