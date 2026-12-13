// The game's signal dispatcher: every action-map signal the player's bindings send.
#include "engine/input.h"

#include "dunia/input.h"
#include "fcse_api.h"

namespace {
    Flashlight::Input::SignalFn g_onSignal = nullptr;

    void OnDispatch(FCSE_MidHookContext* ctx) {
        const auto* signal = *reinterpret_cast<const uint32_t* const*>(ctx->esp + 4);
        if (signal != nullptr) {
            g_onSignal(*signal);
        }
    }
}

namespace Flashlight::Input {

void Install(SignalFn onSignal) {
    g_onSignal = onSignal;
    const uintptr_t entry = Dunia::GameSignalDispatch.address();
    void* site = reinterpret_cast<void*>(entry + Dunia::kGameSignalDispatchSecondInstruction);
    if (entry == 0 || !FCSE::ApiPointer()->MidHook(site, &OnDispatch)) {
        FCSE::ApiPointer()->Log("input: the signal dispatcher could not be hooked - the light never toggles");
    }
}

}
