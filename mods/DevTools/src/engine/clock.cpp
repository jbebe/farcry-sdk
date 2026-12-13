// The game clock.
//
// See docs/docs/engine-internals/architecture.md#the-game-clock.
#include "engine/clock.h"

#include "dunia/game.h"
#include "fcse_api.h"

#include <cstddef>
#include <cstdint>

namespace {
    // The scale the frame time is the real delta times, 1 as the engine leaves it.
    double* Scale() {
        uint8_t* timer = Dunia::CTimer::Instance();
        return timer != nullptr ? &Dunia::Field<double>(timer, Dunia::CTimer::kScale) : nullptr;
    }
}

bool DevTools::Clock::Found() {
    return static_cast<bool>(Dunia::CTimer::InstancePointer);
}

void DevTools::Clock::SetStopped(bool stopped) {
    if (double* scale = Scale()) {
        *scale = stopped ? 0.0 : 1.0;
    }
}

bool DevTools::Clock::Stopped() {
    const double* scale = Scale();
    return scale != nullptr && *scale == 0.0;
}

float DevTools::Clock::RealDelta() {
    const uint8_t* timer = Dunia::CTimer::Instance();
    return timer != nullptr
               ? static_cast<float>(Dunia::Field<double>(timer, Dunia::CTimer::kRealFrameSeconds))
               : 0.0f;
}
