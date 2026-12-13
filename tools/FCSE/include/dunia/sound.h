// The sound system: its vtable, the sound resources it plays from, and the id that means no sound.
#pragma once

#include "dunia/memory.h"
#include "fcse_api.h"

#include <cstddef>
#include <cstdint>

namespace Dunia {

using GetSoundSystemFn = void*(__cdecl*)();
inline FCSE::Relocation<GetSoundSystemFn> GetSoundSystem{FCSE::Uplay(0x006215B0)};

// The id or handle of no sound: what a sound call takes for nothing, and gives back when refused.
inline constexpr uint32_t kNoSound = 0xFFFFFFFF;

}

namespace Dunia::CSoundResource {

// A counted reference to a sound resource; `requested` is clear when the engine makes it.
struct Reference {
    void* resource;
    bool requested;
};

// Fills `out` with the resource of sound `id`, or with nothing for an id it has none for. A null
// `language` is the default one.
using GetFromSoundIdFn = Reference*(__cdecl*)(Reference * out, uint32_t id, const char* language);
inline FCSE::Relocation<GetFromSoundIdFn> GetFromSoundId{FCSE::Uplay(0x006242F0)};

using LockResourceDataFn = void(__fastcall*)(void* resource, void* unused);
inline constexpr size_t kLockResourceDataSlot = 2;

// Takes the resource of sound `id` into `out` and locks its data, so it is loaded when played.
inline void Hold(Reference& out, uint32_t id) {
    GetFromSoundId(&out, id, nullptr);
    if (out.resource != nullptr) {
        Slot<LockResourceDataFn>(out.resource, kLockResourceDataSlot)(out.resource, nullptr);
    }
}

}

namespace Dunia::CSoundSystem {

using PlaySoundFn = uint32_t(__fastcall*)(void* system, void* unused, uint32_t id, int32_t type,
                                          void* callbacks, float volume);
inline constexpr size_t kPlaySoundSlot = 39;

using PlaySoundAtPositionFn = uint32_t(__fastcall*)(void* system, void* unused, uint32_t id,
                                                    int32_t type, const Vec3* position,
                                                    void* answers, float volume);
inline constexpr size_t kPlaySoundAtPositionSlot = 40;

using StopSoundFn = void(__fastcall*)(void* system, void* unused, uint32_t handle, float fade,
                                      uint32_t flags);
inline constexpr size_t kStopSoundSlot = 42;

}
