// The game's signal dispatcher: every action-map signal the player's bindings send.
#include "engine/input.h"

#include "dunia/input.h"
#include "fcse_api.h"

namespace {
    // The dispatcher's second instruction, where the signal is still the first stack argument.
    constexpr ptrdiff_t kSecondInstruction = 5;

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
    auto* site = Dunia::GameSignalDispatch
                     ? reinterpret_cast<uint8_t*>(Dunia::GameSignalDispatch.address()) + kSecondInstruction
                     : nullptr;
    if (site == nullptr || !FCSE::ApiPointer()->MidHook(site, &OnDispatch)) {
        FCSE::ApiPointer()->Log("input: the signal dispatcher could not be hooked - the watch never raises");
    }
}

}
