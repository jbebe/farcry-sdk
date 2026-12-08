// The game's clock.
#include "engine/clock.h"

#include "fcse_api.h"

#include <cstddef>
#include <cstdint>

namespace {
    // The environment manager's time scale and seconds from midnight.
    constexpr ptrdiff_t kTimeScale = 0x25C;
    constexpr ptrdiff_t kSecondsFromMidnight = 0x260;

    // CDynamicEnvironmentManager::SetTimeScale: __thiscall with the scale as its one stack argument.
    using SetTimeScaleFn = void(__fastcall*)(const uint8_t* manager, void* unused, float scale);

    FCSE::Relocation<SetTimeScaleFn> g_setTimeScale{FCSE::Uplay(0x00116DF0)};
    const uint8_t* const* g_manager = nullptr;

    const uint8_t* Manager() { return g_manager != nullptr ? *g_manager : nullptr; }
}

namespace Wristwatch::Clock {

bool Install() {
    g_manager = FCSE::Data<const uint8_t*>(FCSE::Uplay(0x00FE4174));
    if (g_manager == nullptr || !g_setTimeScale) {
        FCSE::ApiPointer()->Log("clock: the environment manager was not found in this build");
        return false;
    }
    return true;
}

bool Seconds(float& seconds) {
    const uint8_t* manager = Manager();
    if (manager == nullptr) {
        return false;
    }
    seconds = *reinterpret_cast<const float*>(manager + kSecondsFromMidnight);
    return true;
}

bool Scale(float& scale) {
    const uint8_t* manager = Manager();
    if (manager == nullptr) {
        return false;
    }
    scale = *reinterpret_cast<const float*>(manager + kTimeScale);
    return true;
}

void SetScale(float scale) {
    if (const uint8_t* manager = Manager()) {
        g_setTimeScale(manager, nullptr, scale);
    }
}

}
