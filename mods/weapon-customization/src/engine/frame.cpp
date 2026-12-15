// The end of the engine's frame, and the world's unloading. See frame.h.
#include "engine/frame.h"

#include "dunia/game.h"
#include "fcse_api.h"

namespace {
    WeaponCustomization::Frame::TickFn g_tick = nullptr;
    WeaponCustomization::Frame::TickFn g_unload = nullptr;
    Dunia::CXGame::UpdateFn g_originalUpdate = nullptr;
    Dunia::CXGame::UnloadWorldFn g_originalUnload = nullptr;

    void __fastcall UpdateDetour(void* game, void* unused) {
        g_originalUpdate(game, unused);
        g_tick();
    }

    void __fastcall UnloadDetour(void* game, void* unused) {
        g_unload();
        g_originalUnload(game, unused);
    }

    bool Hook(uintptr_t site, void* detour, void* original) {
        return FCSE::ApiPointer()->Hook(reinterpret_cast<void*>(site), detour, reinterpret_cast<void**>(original));
    }
}

namespace WeaponCustomization::Frame {

bool Install(TickFn tick, TickFn unload) {
    if (!Dunia::CXGame::Update) {
        FCSE::Logf("frame: CXGame::Update was not found in this build");
        return false;
    }
    g_tick = tick;
    g_unload = unload;
    if (!Hook(Dunia::CXGame::Update.address(), reinterpret_cast<void*>(&UpdateDetour), &g_originalUpdate)) {
        return false;
    }
    if (!Dunia::CXGame::UnloadWorld ||
        !Hook(Dunia::CXGame::UnloadWorld.address(), reinterpret_cast<void*>(&UnloadDetour), &g_originalUnload)) {
        FCSE::Logf("frame: CXGame::UnloadWorld cannot be hooked, so a load that reuses the gun's address "
                   "keeps the setup from before it");
    }
    return true;
}

}
