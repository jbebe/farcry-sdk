// A skeleton's posing, which the plugin's bone writes follow.
#pragma once

#include <cstdint>

namespace Wristwatch::Pose {

using PosedFn = void (*)(uint8_t* skeleton);

// Calls `posed` with each skeleton the engine has just posed. False, and logged, when the posing cannot be hooked.
bool Install(PosedFn posed);

}
