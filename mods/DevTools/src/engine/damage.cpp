#include "engine/damage.h"

#include "dunia/ai.h"
#include "dunia/entity.h"
#include "engine/player.h"

namespace {
    // CEntityEventStims: the stim's level.
    constexpr ptrdiff_t kStimLevel = 0x58;
}

namespace DevTools::Damage {

int Type(const uint8_t* stim) {
    return static_cast<int>(Dunia::CEntityEventStims::TypeOf(stim));
}

int Level(const uint8_t* stim) { return Dunia::Field<int>(stim, kStimLevel); }

void* Instigator(const uint8_t* stim) {
    return Dunia::CEntityProxy::EntityOf(
        Dunia::Field<void*>(stim, Dunia::CEntityEventStims::kInstigator));
}

bool ByPlayer(const uint8_t* stim) {
    void* instigator = Instigator(stim);
    return instigator != nullptr && instigator == Player::Entity();
}

}
