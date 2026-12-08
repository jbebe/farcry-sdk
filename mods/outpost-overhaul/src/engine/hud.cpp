#include "engine/hud.h"

#include "fcse_api.h"

#include <cstdint>

namespace {
    // CFCXObjectiveHudManager::PushNewObjective: __thiscall with the string's section, the objective's
    // type, the string's key, a sound's id and parameter, and the seconds shown; RET 0x18.
    using PushNewObjectiveFn = void(__fastcall*)(void* manager, void* unused, const char* section, int32_t type,
                                                 const char* key, uint32_t sound, int32_t soundParameter,
                                                 float seconds);

    FCSE::Relocation<PushNewObjectiveFn> g_pushNewObjective{FCSE::Uplay(0x00686080)};
    // The manager's instance, null outside a session.
    FCSE::Relocation<void* const*> g_manager{FCSE::Uplay(0x0164A498)};

    // The objective type that draws the guard post's icon.
    constexpr int32_t kGuardPost = 0x14;
    // The sound id and parameter that leave the HUD its default sound.
    constexpr uint32_t kNoSound = 0xFFFFFFFF;
    constexpr int32_t kNoSoundParameter = -1;
    constexpr float kSeconds = 5.0f;
}

namespace OutpostOverhaul::Hud {

void Install() {
    if (!g_pushNewObjective || !g_manager) {
        FCSE::ApiPointer()->Log("hud: the objective message was not found in this build");
    }
}

void Message(const char* section, const char* key) {
    void* manager = g_pushNewObjective && g_manager ? *g_manager.get() : nullptr;
    if (manager != nullptr) {
        g_pushNewObjective(manager, nullptr, section, kGuardPost, key, kNoSound, kNoSoundParameter, kSeconds);
    }
}

}
