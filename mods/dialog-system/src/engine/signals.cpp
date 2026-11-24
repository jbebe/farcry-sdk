// The pause service's listener comes before the player's and gets the same CActionValue, so an id
// rewritten here is the one the player sees; see docs/docs/engine-internals/presentation-and-input.md.
#include "engine/signals.h"

#include "fcse_api.h"

namespace {
    using ListenerFn = bool(__fastcall*)(void* dispatcher, void* unused, uint32_t* signal, void* context);

    // Found past its first instruction, where Inventory Overhaul hooks it too, because DevTools hooks
    // its entry.
    FCSE::Relocation<uint8_t*> g_listenerBody{
        FCSE::Pattern("83 EC 50 A8 01 53 55 56 57 8B F9 75 ?? 83 C8 01 A3")};
    constexpr ptrdiff_t kListenerEntry = -5;

    constexpr ptrdiff_t kValues = 0x04;
    constexpr ptrdiff_t kCount = 0x10;
    // An id no listener knows, which makes a taken signal do nothing.
    constexpr uint32_t kTaken = FCSE::Crc32("DialogSystem.Taken");

    ListenerFn g_original = nullptr;
    DialogSystem::Signals::HandlerFn g_handler = nullptr;

    bool __fastcall ListenerDetour(void* dispatcher, void* unused, uint32_t* signal, void* context) {
        if (signal != nullptr) {
            auto* bytes = reinterpret_cast<uint8_t*>(signal);
            const auto* values = reinterpret_cast<const float*>(bytes + kValues);
            if (g_handler(*signal, values, *reinterpret_cast<uint32_t*>(bytes + kCount))) {
                *signal = kTaken;
            }
        }
        return g_original(dispatcher, unused, signal, context);
    }
}

namespace DialogSystem::Signals {

bool Install(HandlerFn handler) {
    if (!g_listenerBody) {
        FCSE::ApiPointer()->Log("signals: the pause service's listener was not found in this build");
        return false;
    }
    g_handler = handler;
    return FCSE::ApiPointer()->Hook(g_listenerBody.get() + kListenerEntry,
                                    reinterpret_cast<void*>(&ListenerDetour),
                                    reinterpret_cast<void**>(&g_original));
}

}
