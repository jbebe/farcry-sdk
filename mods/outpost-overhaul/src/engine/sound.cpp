#include "engine/sound.h"

#include "fcse_api.h"

#include <algorithm>
#include <vector>

namespace {
    // A counted reference to a bank; `requested` says whether it holds a load request.
    struct SoundResourceRef {
        void* resource;
        bool requested;
    };

    using GetSoundSystemFn = void*(__cdecl*)();
    using GetFromSoundIdFn = SoundResourceRef*(__cdecl*)(SoundResourceRef* out, uint32_t id, const char* language);
    using RequestLoadFn = void(__thiscall*)(void* resource);
    using PlaySoundAtPositionFn = uint32_t(__thiscall*)(void* system, uint32_t id, int32_t type, const void* position,
                                                        uint32_t unused, float volume);

    FCSE::Relocation<GetSoundSystemFn> g_getSoundSystem{FCSE::Uplay(0x006215B0)};
    FCSE::Relocation<GetFromSoundIdFn> g_getFromSoundId{FCSE::Uplay(0x006242F0)};

    constexpr size_t kRequestLoadSlot = 0x08 / sizeof(void*);
    constexpr size_t kPlaySoundAtPositionSlot = 0xA0 / sizeof(void*);
    // The sound type every vehicle's sounds play as, and the handle of a play the engine refused.
    constexpr int32_t kVehicles = 13;
    constexpr uint32_t kRefused = 0xFFFFFFFF;

    bool g_ready = false;
    std::vector<uint32_t> g_held;

    template <typename Fn>
    Fn Slot(void* object, size_t index) {
        return reinterpret_cast<Fn>((*static_cast<void***>(object))[index]);
    }
}

namespace OutpostOverhaul::Sound {

void Install() {
    g_ready = g_getSoundSystem && g_getFromSoundId;
    if (!g_ready) {
        FCSE::ApiPointer()->Log("sound: the sound system's calls were not found in this build");
    }
}

void Hold(uint32_t id) {
    if (!g_ready || std::find(g_held.begin(), g_held.end(), id) != g_held.end()) {
        return;
    }
    g_held.push_back(id);
    SoundResourceRef ref{};
    g_getFromSoundId(&ref, id, nullptr);
    if (ref.resource != nullptr) {
        Slot<RequestLoadFn>(ref.resource, kRequestLoadSlot)(ref.resource);
    }
}

bool Play(uint32_t id, const float* position) {
    void* system = g_ready ? g_getSoundSystem() : nullptr;
    return system != nullptr && Slot<PlaySoundAtPositionFn>(system, kPlaySoundAtPositionSlot)(
                                    system, id, kVehicles, position, 0, 0.0f) != kRefused;
}

}
