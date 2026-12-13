#include "engine/input.h"

#include "dunia/input.h"
#include "fcse_api.h"

namespace {
    ThirdPerson::Input::SignalFn g_onSignal = nullptr;

    void OnDispatch(FCSE_MidHookContext* ctx) {
        const auto* signal = *reinterpret_cast<const uint32_t* const*>(ctx->esp + 4);
        if (signal != nullptr) {
            g_onSignal(*signal);
        }
    }
}

bool ThirdPerson::Input::Install(SignalFn onSignal) {
    if (!Dunia::GameSignalDispatch) {
        FCSE::ApiPointer()->Log("input: the signal dispatcher was not found in this build");
        return false;
    }
    g_onSignal = onSignal;
    if (!FCSE::ApiPointer()->MidHook(reinterpret_cast<void*>(Dunia::GameSignalDispatch.address()), &OnDispatch)) {
        FCSE::ApiPointer()->Log("input: the signal dispatcher could not be hooked");
        return false;
    }
    return true;
}
