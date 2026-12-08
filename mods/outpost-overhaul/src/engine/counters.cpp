#include "engine/counters.h"

#include "engine/entity.h"
#include "engine/game.h"
#include "engine/memory.h"
#include "fcse_api.h"
#include "posts.h"

namespace {
    using namespace OutpostOverhaul;

    // __thiscall with the stim, RET 4.
    using DamageHealthFn = void(__fastcall*)(void* counters, void* unused, const uint8_t* stim);

    FCSE::Relocation<DamageHealthFn> g_damageHealth{FCSE::Uplay(0x0069C9C0)};
    DamageHealthFn g_originalDamageHealth = nullptr;

    // CEntityEventStims' instigator, a holder.
    constexpr ptrdiff_t kStimInstigator = 0x40;

    bool FromPlayer(const uint8_t* stim) {
        const void* entity = Entity::Of(Read<const void*>(stim, kStimInstigator));
        return entity != nullptr && entity == Game::PlayerEntity();
    }

    void __fastcall DamageHealthDetour(void* counters, void* unused, const uint8_t* stim) {
        void* soldier = FCSE::ApiPointer()->EntityData->EntityOf(counters);
        const uint64_t id = soldier != nullptr ? Entity::Id(soldier) : 0;
        if (!Posts::IsGuard(id)) {
            g_originalDamageHealth(counters, unused, stim);
            return;
        }
        const float before = Entity::Health(soldier).value_or(0.0f);
        g_originalDamageHealth(counters, unused, stim);
        if (before > 0.0f && Entity::Health(soldier).value_or(0.0f) <= 0.0f) {
            Posts::Killed(id, FromPlayer(stim));
        }
    }
}

namespace OutpostOverhaul::Counters {

bool Install() {
    if (!Hook(g_damageHealth, &DamageHealthDetour, &g_originalDamageHealth)) {
        FCSE::ApiPointer()->Log("counters: a soldier's damage was not found in this build");
        return false;
    }
    return true;
}

}
