// The safehouses the player has unlocked.
#pragma once

namespace Wristwatch::Safehouse {

// False, and logged, when this build lacks what the safehouse list needs.
bool Install();

// Whether any safehouse in the loaded world is unlocked; false before the list exists.
bool AnyUnlocked();

}
