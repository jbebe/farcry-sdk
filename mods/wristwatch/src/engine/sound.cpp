// The game's sound system and its mix presets.
#include "engine/sound.h"

#include "fcse_api.h"

namespace {
    using GetSoundSystemFn = void*(__cdecl*)();
    // The system's PlaySound, __thiscall with four stack arguments.
    using PlaySoundFn = uint32_t(__thiscall*)(void* system, uint32_t id, int32_t type, void* callbacks, float volume);
    // CMixingManager's ApplyPreset and RemovePreset, __thiscall with two stack arguments.
    using ApplyPresetFn = void(__fastcall*)(void* mixing, void* unused, uint32_t preset, float fade);
    using RemovePresetFn = void(__fastcall*)(void* mixing, void* unused, uint32_t preset, bool immediate);

    FCSE::Relocation<GetSoundSystemFn> g_getSoundSystem{FCSE::Uplay(0x006215B0)};
    FCSE::Relocation<ApplyPresetFn> g_apply{FCSE::Uplay(0x006281F0)};
    FCSE::Relocation<RemovePresetFn> g_remove{FCSE::Uplay(0x00628370)};
    void* const* g_mixing = nullptr;

    constexpr size_t kPlaySoundSlot = 0x9C / sizeof(void*);

    void* Mixing() { return g_mixing != nullptr ? *g_mixing : nullptr; }
}

namespace Wristwatch::Sound {

bool Install() {
    g_mixing = FCSE::Data<void*>(FCSE::Uplay(0x01648F3C));
    if (!g_getSoundSystem || !g_apply || !g_remove || g_mixing == nullptr) {
        FCSE::ApiPointer()->Log("sound: the sound system or the mixing manager was not found in this build");
        return false;
    }
    return true;
}

void Play(uint32_t id, int32_t type) {
    void* system = g_getSoundSystem();
    if (system != nullptr) {
        reinterpret_cast<PlaySoundFn*>(*static_cast<void***>(system))[kPlaySoundSlot](system, id, type, nullptr, 0.0f);
    }
}

void ApplyPreset(uint32_t preset) {
    if (void* mixing = Mixing()) {
        g_apply(mixing, nullptr, preset, 0.0f);
    }
}

void RemovePreset(uint32_t preset) {
    if (void* mixing = Mixing()) {
        g_remove(mixing, nullptr, preset, false);
    }
}

}
