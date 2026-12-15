// See world_unload.h.
#include "engine/world_unload.h"

#include "dunia/game.h"
#include "engine/memory.h"
#include "fcse_api.h"

namespace {
    AimingOverhaul::WorldUnload::UnloadFn g_unload = nullptr;
    Dunia::CXGame::UnloadWorldFn g_original = nullptr;

    void __fastcall UnloadDetour(void* game, void* unused) {
        g_unload();
        g_original(game, unused);
    }
}

bool AimingOverhaul::WorldUnload::Install(UnloadFn unload) {
    g_unload = unload;
    if (!Dunia::CXGame::UnloadWorld || !Hook(Dunia::CXGame::UnloadWorld.address(), &UnloadDetour, &g_original)) {
        FCSE::ApiPointer()->Log("world unload: CXGame::UnloadWorld cannot be hooked, so a load that puts "
                                "a gun where the last one was keeps what was read of the last");
        return false;
    }
    return true;
}
