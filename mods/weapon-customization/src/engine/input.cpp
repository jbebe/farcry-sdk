// The game's signal dispatcher: every action-map signal the player's bindings send.
#include "engine/input.h"

#include "dunia/input.h"
#include "fcse_api.h"

namespace {
    WeaponCustomization::Input::SignalFn g_onSignal = nullptr;

    void OnDispatch(FCSE_MidHookContext* ctx) {
        auto* signal = *reinterpret_cast<uint32_t* const*>(ctx->esp + 4);
        if (signal != nullptr) {
            *signal = g_onSignal(*signal);
        }
    }
}

namespace WeaponCustomization::Input {

void Install(SignalFn onSignal) {
    g_onSignal = onSignal;
    const uintptr_t entry = Dunia::GameSignalDispatch.address();
    void* site = reinterpret_cast<void*>(entry + Dunia::kGameSignalDispatchSecondInstruction);
    if (entry == 0 || !FCSE::ApiPointer()->MidHook(site, &OnDispatch)) {
        FCSE::Logf("input: the signal dispatcher could not be hooked - the key does nothing");
    }
}

}
