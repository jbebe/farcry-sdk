// The world's unloading, which frees every entity in it.
#include "engine/world.h"

#include "fcse_api.h"

namespace {
    using UnloadWorldFn = void(__fastcall*)(void* game, void* unused);

    FCSE::Relocation<UnloadWorldFn> g_site{FCSE::Uplay(0x00658AF0)};
    UnloadWorldFn g_original = nullptr;
    Wristwatch::World::UnloadFn g_onUnload = nullptr;

    void __fastcall UnloadDetour(void* game, void* unused) {
        g_onUnload();
        g_original(game, unused);
    }
}

namespace Wristwatch::World {

bool Install(UnloadFn onUnload) {
    const FCSE_PluginAPI* api = FCSE::ApiPointer();
    if (!g_site) {
        api->Log("world: CXGame::UnloadWorld was not found in this build");
        return false;
    }
    g_onUnload = onUnload;
    return api->Hook(reinterpret_cast<void*>(g_site.address()), reinterpret_cast<void*>(&UnloadDetour),
                     reinterpret_cast<void**>(&g_original));
}

}
