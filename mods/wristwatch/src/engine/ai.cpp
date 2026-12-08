// The game's AI: whether the mercs have noticed the player.
#include "engine/ai.h"

#include "engine/memory.h"
#include "fcse_api.h"

namespace {
    using Wristwatch::Field;

    // The class registration CArmy's own scan runs while its id is zero.
    using RegisterFn = void(__fastcall*)(void* unused);
    using HierarchyFn = const uint8_t*(__fastcall*)(uint8_t* agent);
    // The agent's GetPos: __thiscall with the output vector as its one stack argument.
    using GetPosFn = const float*(__fastcall*)(uint8_t* agent, void* unused, float* out);

    FCSE::Relocation<RegisterFn> g_register{FCSE::Uplay(0x00909690)};
    const uint8_t* const* g_engine = nullptr;
    const uint32_t* g_registered = nullptr;
    const uint32_t* g_pawnAgentClass = nullptr;

    constexpr ptrdiff_t kEngineWorld = 0x0C;
    constexpr ptrdiff_t kWorldArmies[] = {0xB0, 0xB4};
    constexpr ptrdiff_t kArmyAgents = 0x68;
    constexpr ptrdiff_t kArmyCount = 0x6C;
    constexpr size_t kHierarchySlot = 0x04 / sizeof(void*);
    constexpr size_t kGetPosSlot = 0x78 / sizeof(void*);
    // A hierarchy's depth and its leaf class.
    constexpr ptrdiff_t kHierarchyDepth = 0x04;
    constexpr ptrdiff_t kHierarchyClass = 0x1C;
    constexpr uint32_t kMinDepth = 6;
    // The agent's state, and the flags that take it out of the count.
    constexpr ptrdiff_t kAgentState = 0x274;
    constexpr ptrdiff_t kAgentFlagA = 0x9E0;
    constexpr ptrdiff_t kAgentFlagB = 0x69C;
    constexpr ptrdiff_t kAgentFlagC = 0x208;
    constexpr int32_t kFirstAlerted = 2;
    constexpr int32_t kLastAlerted = 5;

    template <typename Fn>
    Fn Slot(uint8_t* object, size_t index) {
        return reinterpret_cast<Fn>(Field<void**>(object, 0)[index]);
    }

    bool PawnAgent(uint8_t* agent) {
        const uint8_t* hierarchy = Slot<HierarchyFn>(agent, kHierarchySlot)(agent);
        return hierarchy != nullptr && *reinterpret_cast<const uint32_t*>(hierarchy + kHierarchyDepth) >= kMinDepth &&
               *reinterpret_cast<const uint32_t*>(hierarchy + kHierarchyClass) == *g_pawnAgentClass &&
               Field<uint8_t>(agent, kAgentFlagA) == 0 && Field<uint32_t>(agent, kAgentFlagB) == 0 &&
               Field<uint8_t>(agent, kAgentFlagC) == 0;
    }
}

namespace Wristwatch::Ai {

bool Install() {
    g_engine = FCSE::Data<const uint8_t*>(FCSE::Uplay(0x01607408));
    g_registered = FCSE::Data<uint32_t>(FCSE::Uplay(0x01654984));
    g_pawnAgentClass = FCSE::Data<uint32_t>(FCSE::Uplay(0x016549A0));
    if (g_engine == nullptr || g_registered == nullptr || g_pawnAgentClass == nullptr || !g_register) {
        FCSE::ApiPointer()->Log("ai: the AI engine or the agent class was not found in this build");
        return false;
    }
    return true;
}

bool Alerted(const float position[3], float radius) {
    uint8_t* engine = g_engine != nullptr ? const_cast<uint8_t*>(*g_engine) : nullptr;
    uint8_t* world = engine != nullptr ? Field<uint8_t*>(engine, kEngineWorld) : nullptr;
    if (world == nullptr) {
        return false;
    }
    if (*g_registered == 0) {
        g_register(nullptr);
    }
    for (const ptrdiff_t armyAt : kWorldArmies) {
        uint8_t* army = Field<uint8_t*>(world, armyAt);
        uint8_t* const* agents = army != nullptr ? Field<uint8_t* const*>(army, kArmyAgents) : nullptr;
        if (agents == nullptr) {
            continue;
        }
        const uint32_t count = Field<uint32_t>(army, kArmyCount);
        for (uint32_t i = 0; i < count; ++i) {
            uint8_t* agent = agents[i];
            if (agent == nullptr || !PawnAgent(agent)) {
                continue;
            }
            const int32_t state = Field<int32_t>(agent, kAgentState);
            if (state < kFirstAlerted || state > kLastAlerted) {
                continue;
            }
            float at[3];
            const float* got = Slot<GetPosFn>(agent, kGetPosSlot)(agent, nullptr, at);
            if (got == nullptr) {
                continue;
            }
            const float dx = got[0] - position[0], dy = got[1] - position[1], dz = got[2] - position[2];
            if (dx * dx + dy * dy + dz * dz < radius * radius) {
                return true;
            }
        }
    }
    return false;
}

}
