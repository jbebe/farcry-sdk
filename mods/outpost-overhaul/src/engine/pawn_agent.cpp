#include "engine/pawn_agent.h"

#include "engine/entity.h"
#include "engine/game.h"
#include "engine/memory.h"
#include "fcse_api.h"
#include "patrols.h"
#include "posts.h"

#include <array>
#include <optional>
#include <utility>

namespace {
    using namespace OutpostOverhaul;

    // __thiscall, no stack arguments, ending in a tail jump.
    using FinalizeFn = void(__fastcall*)(uint8_t* agent, void* unused);

    FCSE::Relocation<FinalizeFn> g_finalize{FCSE::Uplay(0x00964150)};
    FinalizeFn g_originalFinalize = nullptr;

    constexpr ptrdiff_t kAgentHolder = 0x04;
    constexpr ptrdiff_t kAgentArmy = 0x26C;
    constexpr ptrdiff_t kAgentOppositeArmy = 0x94D;
    // The special character type, and the civilians'.
    constexpr ptrdiff_t kAgentSpecialType = 0x69C;
    constexpr int32_t kCivilian = 33;

    using AgentFn = const uint8_t* (*)(const FCSE_MidHookContext* ctx);

    const uint8_t* At(uintptr_t address) { return reinterpret_cast<const uint8_t*>(address); }

    // A place where the engine tests whether two pawns are of one army: where in the code around it the test
    // starts and two of one army continue, and the two CPawnAgents there, the other's null when he is not one.
    struct Site {
        FCSE::Pattern pattern;
        ptrdiff_t test;
        ptrdiff_t sameArmy;
        AgentFn soldier;
        AgentFn other;
    };

    const Site kSites[] = {
        // CPawnAgent::IsTargetFriendly's last compare; "same" answers true.
        {FCSE::Pattern("8B 4C 24 14 39 8D 6C 02 00 00 75 0D 84 DB 75 09 5F 5B 5E B0 01 5D C2 04 00"), 0x04, 0x10,
         [](const FCSE_MidHookContext* ctx) { return At(ctx->ebp); },
         [](const FCSE_MidHookContext* ctx) { return At(ctx->edi); }},
        // CPawnAgent::CalculateEnemyInfo; "same" drops the target.
        {FCSE::Pattern("8B 95 6C 02 00 00 3B 93 6C 02 00 00 75 14 8B CB E8 ?? ?? ?? ?? 83 B8 98 04 00 00 04 0F 85 ?? "
                       "?? ?? ??"),
         0x00, 0x0E, [](const FCSE_MidHookContext* ctx) { return At(ctx->ebx); },
         [](const FCSE_MidHookContext* ctx) { return At(ctx->ebp); }},
        // CSensoryStimProcessor::CheckEmitterType, the listener in ECX, the emitter in EDI.
        {FCSE::Pattern("8B 54 24 18 8B 4A 04 8B 87 6C 02 00 00 3B 81 6C 02 00 00 75 1E E8 ?? ?? ?? ?? 83 B8 98 04 00 "
                       "00 04 75 28"),
         0x07, 0x15, [](const FCSE_MidHookContext* ctx) { return At(ctx->ecx); },
         [](const FCSE_MidHookContext* ctx) { return At(ctx->edi); }},
        // CSensoryStimProcessor::OnBulletShot, the listener in ECX, the shooter in EBX.
        {FCSE::Pattern("8B 4E 04 8B 93 6C 02 00 00 3B 91 6C 02 00 00 75 36 E8 ?? ?? ?? ?? 83 B8 98 04 00 00 04 74 28"),
         0x03, 0x11, [](const FCSE_MidHookContext* ctx) { return At(ctx->ecx); },
         [](const FCSE_MidHookContext* ctx) { return At(ctx->ebx); }},
        // CTaskFindVisualThreat::DoRun, the soldier in ECX, the seen pawn in ESI; "same" takes him for no threat.
        {FCSE::Pattern("8B 4F 34 3B A9 6C 02 00 00 74 14"), 0x03, 0x1F,
         [](const FCSE_MidHookContext* ctx) { return At(ctx->ecx); },
         [](const FCSE_MidHookContext* ctx) { return At(ctx->esi); }},
    };
    constexpr size_t kSiteCount = std::size(kSites);

    std::array<uintptr_t, kSiteCount> g_starts{};

    uint64_t SoldierOf(const uint8_t* agent) {
        const void* entity = Entity::Of(Read<const void*>(agent, kAgentHolder));
        return entity != nullptr ? Entity::Id(entity) : 0;
    }

    // Whether a pawn is a civilian of a patrol that is out as civilians.
    bool RoadCivilian(const uint8_t* agent) {
        return Read<int32_t>(agent, kAgentSpecialType) == kCivilian && Patrols::IsCivilian(SoldierOf(agent));
    }

    // Whether `soldier` leaves `other` alone though their armies differ: a road civilian and anyone, or a guard
    // of a post on the player's side and anyone of the player's army, either way round. The player himself
    // spares nobody: he may shoot whom he likes.
    bool Spares(const uint8_t* soldier, const uint8_t* other) {
        if (soldier == nullptr || soldier == Game::PlayerAgent()) {
            return false;
        }
        // A target that is no pawn, such as the player's car, which the engine takes for the player's army.
        if (other == nullptr) {
            return RoadCivilian(soldier) || (Posts::AnySpared() && Posts::IsSpared(SoldierOf(soldier)));
        }
        const int32_t army = Read<int32_t>(soldier, kAgentArmy);
        const int32_t otherArmy = Read<int32_t>(other, kAgentArmy);
        if (army == otherArmy) {
            return false;
        }
        if (RoadCivilian(soldier) || RoadCivilian(other)) {
            return true;
        }
        const bool grey = army == Game::kGreyArmy;
        return (grey || otherArmy == Game::kGreyArmy) && Posts::AnySpared() &&
               Posts::IsSpared(SoldierOf(grey ? other : soldier));
    }

    template <size_t Row>
    void OnSite(FCSE_MidHookContext* ctx) {
        const Site& site = kSites[Row];
        if (Spares(site.soldier(ctx), site.other(ctx))) {
            ctx->eip = g_starts[Row] + site.sameArmy;
        }
    }

    template <size_t... Rows>
    constexpr std::array<FCSE_MidHookHandler, kSiteCount> Handlers(std::index_sequence<Rows...>) {
        return {&OnSite<Rows>...};
    }
    constexpr auto kHandlers = Handlers(std::make_index_sequence<kSiteCount>());

    void __fastcall FinalizeDetour(uint8_t* agent, void* unused) {
        const uint64_t soldier = SoldierOf(agent);
        const std::optional<bool> friendly = Posts::Spawning(soldier);
        if (friendly) {
            Field<uint8_t>(agent, kAgentOppositeArmy) = 0;
        }
        g_originalFinalize(agent, unused);
        if (friendly) {
            Posts::Spawned(soldier, Read<void*>(agent, kAgentHolder), *friendly);
        }
    }
}

namespace OutpostOverhaul::PawnAgent {

bool Install() {
    const FCSE_PluginAPI* api = FCSE::ApiPointer();
    bool found = true;
    for (size_t row = 0; row < kSiteCount; ++row) {
        g_starts[row] = api->FindPattern(kSites[row].pattern.text, nullptr);
        found = found && g_starts[row] != 0;
    }
    bool hooked = found && Hook(g_finalize, &FinalizeDetour, &g_originalFinalize);
    for (size_t row = 0; row < kSiteCount && hooked; ++row) {
        hooked = api->MidHook(reinterpret_cast<void*>(g_starts[row] + kSites[row].test), kHandlers[row]);
    }
    if (!hooked) {
        api->Log("pawn agent: a soldier's army or the engine's tests of two armies were not found in this build");
        return false;
    }
    return true;
}

}
