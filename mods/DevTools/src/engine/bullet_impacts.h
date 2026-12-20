// Where the bullets hit, copied out of the engine's puff spawns, every gun's, for another thread to
// draw. Which hits spawn a puff: docs/docs/engine-internals/stims-and-damage.md.
#pragma once

#include <array>
#include <vector>

namespace DevTools::BulletImpacts {

struct Impact {
    std::array<float, 3> point;
    bool byPlayer;
    // The game's seconds when it landed.
    double at;
};

// How long an impact is kept, in game seconds.
inline constexpr double kLifetime = 4.0;

// Starts or stops copying. Stopping forgets what was copied.
void Record(bool on);

// Replaces `out` with every impact younger than kLifetime. Safe from any thread.
void Snapshot(std::vector<Impact>& out);

// Hooks the puff spawn. Call once from FCSE_Load; logs if it is not found.
void Install();

}
