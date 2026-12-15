// Playing a sound event by id through the game's sound system. See
// docs/docs/file-formats/spk.md#what-loads-the-child-bank-depload.
#include "engine/sound.h"

#include "dunia/sound.h"
#include "fcse_api.h"

#include <unordered_map>

namespace {
    std::unordered_map<uint32_t, Dunia::CSoundResource::Reference> g_held;
}

namespace WeaponCustomization::Sound {

void Hold(uint32_t id) {
    if (id == Dunia::kNoSound || !Dunia::CSoundResource::GetFromSoundId || g_held.contains(id)) {
        return;
    }
    Dunia::CSoundResource::Hold(g_held[id], id);
}

void Play(uint32_t id, int32_t type) {
    void* system = Dunia::GetSoundSystem ? Dunia::GetSoundSystem() : nullptr;
    if (system != nullptr && id != Dunia::kNoSound) {
        Dunia::Slot<Dunia::CSoundSystem::PlaySoundFn>(system, Dunia::CSoundSystem::kPlaySoundSlot)(
            system, nullptr, id, type, nullptr, 0.0f);
    }
}

}
