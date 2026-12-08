#include "engine/game.h"

#include "engine/entity.h"
#include "engine/memory.h"
#include "fcse_api.h"

namespace {
    using UpdateFn = void(__fastcall*)(void* self, void* unused);
    using GetTerminalFn = void*(__cdecl*)();
    using FlagFn = bool(__cdecl*)();
    using DescriptorFn = uint8_t*(__cdecl*)();
    using WorldNameFn = const char*(__fastcall*)(uint8_t* descriptor);

    // CXGame::Update, __thiscall with no stack arguments.
    FCSE::Relocation<UpdateFn> g_update{FCSE::Uplay(0x0065AEA0)};
    UpdateFn g_originalUpdate = nullptr;
    OutpostOverhaul::Game::TickFn g_tick = nullptr;

    // The local player's CTerminal, and the CPawnAgent CPawnAgent::Finalize records as the player's.
    FCSE::Relocation<GetTerminalFn> g_getTerminal{FCSE::Uplay(0x00831870)};
    FCSE::Relocation<const void* const*> g_playerAgent{FCSE::Uplay(0x01652108)};
    constexpr ptrdiff_t kTerminalPlayer = 0x04;
    constexpr ptrdiff_t kPlayerHolder = 0x08;

    // Whether the render thread's loading loop runs.
    FCSE::Relocation<FlagFn> g_loading{FCSE::Uplay(0x0032D710)};

    // CWorldDescriptor's instance, made on first use, and CWorldDescriptorImpl::GetName.
    FCSE::Relocation<DescriptorFn> g_descriptor{FCSE::Uplay(0x002A1480)};
    FCSE::Relocation<WorldNameFn> g_worldName{FCSE::Uplay(0x002A28C0)};

    // The frame's call to the environment manager's Update, whose `this` is loaded from the manager's
    // global by the `mov ecx` 16 bytes in; in the manager, the clock and the counted days.
    FCSE::Relocation<uint8_t*> g_environmentUpdate{FCSE::Pattern(
        "8B 35 ?? ?? ?? ?? 51 8B CE E8 ?? ?? ?? ?? 8B 0D ?? ?? ?? ?? E8 ?? ?? ?? ?? 8B 15 ?? ?? ?? ?? "
        "F2 0F 10 42 38")};
    constexpr ptrdiff_t kEnvironmentGlobal = 16;
    constexpr ptrdiff_t kSecondsFromMidnight = 0x260;
    constexpr ptrdiff_t kCountedDays = 0x4EC;
    constexpr double kDay = 86400.0;
    const uint8_t* const* g_environment = nullptr;

    void __fastcall UpdateDetour(void* self, void* unused) {
        g_originalUpdate(self, unused);
        g_tick();
    }
}

namespace OutpostOverhaul::Game {

bool Install(TickFn tick) {
    const FCSE_PluginAPI* api = FCSE::ApiPointer();
    if (g_environmentUpdate) {
        g_environment = Read<const uint8_t* const*>(g_environmentUpdate.get(), kEnvironmentGlobal);
    }
    if (!g_update || !g_getTerminal || !g_playerAgent || !g_loading || !g_descriptor || !g_worldName ||
        g_environment == nullptr) {
        api->Log("game: the frame, the player, the world or the clock was not found in this build");
        return false;
    }
    g_tick = tick;
    return Hook(g_update, &UpdateDetour, &g_originalUpdate);
}

void* PlayerEntity() {
    void* terminal = g_getTerminal();
    const void* player = terminal != nullptr ? Read<const void*>(terminal, kTerminalPlayer) : nullptr;
    return Entity::Of(player != nullptr ? Read<const void*>(player, kPlayerHolder) : nullptr);
}

const void* PlayerAgent() { return *g_playerAgent.get(); }

bool Loading() { return g_loading(); }

const char* WorldName() { return g_worldName(g_descriptor()); }

bool Days(double& days) {
    const uint8_t* manager = *g_environment;
    if (manager == nullptr) {
        return false;
    }
    days = Read<uint32_t>(manager, kCountedDays) + Read<float>(manager, kSecondsFromMidnight) / kDay;
    return true;
}

}
