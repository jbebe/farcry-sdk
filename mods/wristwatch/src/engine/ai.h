// The game's AI: whether the mercs have noticed the player.
#pragma once

namespace Wristwatch::Ai {

// False, and logged, when this build lacks the AI engine.
bool Install();

// Whether any merc within `radius` metres of `position` is alerted: searching, in combat or alarmed.
bool Alerted(const float position[3], float radius);

}
