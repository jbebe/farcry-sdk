// The game's clock.
#pragma once

#include <numbers>

namespace Wristwatch::Clock {

// One full turn, radians.
inline constexpr float kTurn = 2.0f * std::numbers::pi_v<float>;

// False, and logged, when this build lacks the environment manager.
bool Install();

// Seconds from midnight in the game's day; false before the manager exists.
bool Seconds(float& seconds);

// The day's time scale, game seconds per real second; false before the manager exists.
bool Scale(float& scale);
// Sets the time scale through the engine; does nothing before the manager exists.
void SetScale(float scale);

}
