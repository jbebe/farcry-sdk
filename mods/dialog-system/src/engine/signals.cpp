// The pause service's listener comes before the player's and gets the same CActionValue, so an id
// rewritten here is the one the player sees; see docs/docs/engine-internals/presentation-and-input.md.
#include "engine/signals.h"

#include "dunia/input.h"
#include "fcse_api.h"

namespace {
    constexpr ptrdiff_t kValues = 0x04;
    constexpr ptrdiff_t kCount = 0x10;
    // An id no listener knows, which makes a taken signal do nothing.
    constexpr uint32_t kTaken = FCSE::Crc32("DialogSystem.Taken");

    Dunia::GameSignalDispatchFn g_original = nullptr;
    DialogSystem::Signals::HandlerFn g_handler = nullptr;

    bool __fastcall ListenerDetour(void* dispatcher, void* unused, uint32_t* signal, void* context) {
        if (signal != nullptr) {
            auto* bytes = reinterpret_cast<const uint8_t*>(signal);
            const auto* values = reinterpret_cast<const float*>(bytes + kValues);
            if (g_handler(*signal, values, *reinterpret_cast<const uint32_t*>(bytes + kCount))) {
                *signal = kTaken;
            }
        }
        return g_original(dispatcher, unused, signal, context);
    }
}

namespace DialogSystem::Signals {

bool Install(HandlerFn handler) {
    if (!Dunia::GameSignalDispatch) {
        FCSE::ApiPointer()->Log("signals: the pause service's listener was not found in this build");
        return false;
    }
    g_handler = handler;
    return FCSE::ApiPointer()->Hook(reinterpret_cast<void*>(Dunia::GameSignalDispatch.address()),
                                    reinterpret_cast<void*>(&ListenerDetour),
                                    reinterpret_cast<void**>(&g_original));
}

}
