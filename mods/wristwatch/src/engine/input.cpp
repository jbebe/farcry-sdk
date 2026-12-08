// The game's signal dispatcher: every action-map signal the player's bindings send.
#include "engine/input.h"

#include "fcse_api.h"

namespace {
    // The dispatcher's second instruction, where the signal is still the first stack argument. The
    // pattern starts past the entry, which DevTools' hook rewrites.
    FCSE::Relocation<uint8_t*> g_dispatch{FCSE::Pattern("83 EC 50 A8 01 53 55 56 57 8B F9 75 ?? 83 C8 01 A3")};

    Wristwatch::Input::SignalFn g_onSignal = nullptr;

    void OnDispatch(FCSE_MidHookContext* ctx) {
        auto* signal = *reinterpret_cast<uint32_t* const*>(ctx->esp + 4);
        if (signal != nullptr) {
            *signal = g_onSignal(*signal);
        }
    }
}

namespace Wristwatch::Input {

void Install(SignalFn onSignal) {
    g_onSignal = onSignal;
    if (!g_dispatch || !FCSE::ApiPointer()->MidHook(g_dispatch.get(), &OnDispatch)) {
        FCSE::ApiPointer()->Log("input: the signal dispatcher could not be hooked - the watch never raises");
    }
}

}
