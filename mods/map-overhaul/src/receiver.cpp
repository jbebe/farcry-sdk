#include "receiver.h"

#include "engine.h"
#include "fcse_api.h"
#include "fold.h"
#include "sound.h"

#include <cmath>

namespace MapOverhaul::Receiver {

namespace {
    using Engine::Field;

    using UpdateFn = void(__fastcall*)(void* game, void* unused);
    using GetTerminalFn = uint8_t*(__cdecl*)();
    using GetEntityFn = uint8_t**(__fastcall*)(void* system, void* unused, uint8_t** out, uint32_t idLow,
                                               uint32_t idHigh);
    using DestroyHandleFn = void(__fastcall*)(uint8_t* handle, void* unused);
    using FreeFn = void(__cdecl*)(void* memory);
    using IsPickableFn = bool(__fastcall*)(uint8_t* component, void* unused);

    // CXGame::Update, once a frame on the game thread.
    FCSE::Relocation<UpdateFn> g_update{FCSE::Uplay(0x0065AEA0)};
    UpdateFn g_originalUpdate = nullptr;
    // The local player's CTerminal, and the game clock, which stands still while the game is paused.
    FCSE::Relocation<GetTerminalFn> g_getTerminal{FCSE::Uplay(0x00831870)};
    FCSE::Relocation<uint8_t* const*> g_clock{FCSE::Uplay(0x01606360)};
    // CEntitySystem's instance and its GetGenericEntity, a counted handle on an entity by its id; a handle's
    // destructor and the engine's free, for the last reference let go.
    FCSE::Relocation<void* const*> g_entitySystem{FCSE::Uplay(0x01644E80)};
    FCSE::Relocation<GetEntityFn> g_getEntity{FCSE::Uplay(0x00055820)};
    FCSE::Relocation<DestroyHandleFn> g_destroyHandle{FCSE::Uplay(0x0029B7F0)};
    FCSE::Relocation<FreeFn> g_free{FCSE::Uplay(0x00228AD0)};
    // The GPS's CFCXCompassObjectives::UpdateDiamondLocator loading CDiamondsManager's handle, its address 2 in.
    FCSE::Relocation<uint8_t*> g_locator{FCSE::Pattern(
        "8B 3D ?? ?? ?? ?? 0F 57 C0 8B 5F 0C F3 0F 11 44 24 10 F3 0F 10 85 00 01 00 00 83 47 08 01")};
    constexpr ptrdiff_t kLocatorManager = 2;

    constexpr ptrdiff_t kClockSeconds = 0x30;
    constexpr ptrdiff_t kTerminalPlayer = 0x04;
    constexpr ptrdiff_t kPlayerHandle = 0x08;
    constexpr ptrdiff_t kHandleCount = 0x08;
    constexpr ptrdiff_t kEntityPosition = 0x60;
    // The manager's cases, each its place, then its entity's id at kCaseId.
    constexpr ptrdiff_t kManagerCases = 0xE0;
    constexpr ptrdiff_t kManagerCaseCount = 0xE4;
    constexpr ptrdiff_t kCaseSize = 0x18;
    constexpr ptrdiff_t kCaseId = 0x10;
    constexpr uint32_t kPickupDiamond = FCSE::Crc32("CPickupDiamond");
    constexpr size_t kIsPickableSlot = 0xA0 / sizeof(void*);

    // The phone's message alert in this layer's bank, played through the player's own foley.
    constexpr uint32_t kBeep = 0x00F80002;
    constexpr int32_t kFoleyPlayer = 15;
    constexpr float kRange = 50.0f;
    // Beeps a second at the range and at the case, 20 and 130 a minute.
    constexpr float kSlowest = 20.0f / 60.0f;
    constexpr float kFastest = 130.0f / 60.0f;
    // A longer step of the clock, a load, counts as none.
    constexpr float kMaxStep = 0.25f;

    uint8_t* const* g_manager = nullptr;
    double g_lastClock = 0.0;
    float g_wait = 0.0f;
    bool g_logged = false;

    uint8_t* PlayerEntity() {
        uint8_t* terminal = g_getTerminal();
        uint8_t* player = terminal != nullptr ? Field<uint8_t*>(terminal, kTerminalPlayer) : nullptr;
        return player != nullptr ? Engine::EntityOf(Field<uint8_t*>(player, kPlayerHandle)) : nullptr;
    }

    // As the GPS counts a case.
    bool Counts(uint32_t idLow, uint32_t idHigh) {
        uint8_t* handle = nullptr;
        g_getEntity(*g_entitySystem.get(), nullptr, &handle, idLow, idHigh);
        uint8_t* entity = Engine::EntityOf(handle);
        bool counts = false;
        if (entity != nullptr) {
            uint8_t* pickup = Engine::ComponentOf(entity, kPickupDiamond);
            counts = pickup == nullptr || Field<IsPickableFn*>(pickup, 0)[kIsPickableSlot](pickup, nullptr);
        }
        if (handle != nullptr && --Field<int32_t>(handle, kHandleCount) == 0) {
            g_destroyHandle(handle, nullptr);
            g_free(handle);
        }
        return counts;
    }

    // The distance to the nearest case that counts within the range, or a negative for none.
    float Nearest(const float* place) {
        uint8_t* manager = *g_manager != nullptr ? Engine::EntityOf(*g_manager) : nullptr;
        if (manager == nullptr) {
            return -1.0f;
        }
        const uint8_t* cases = Field<uint8_t*>(manager, kManagerCases);
        const uint32_t count = Field<uint32_t>(manager, kManagerCaseCount);
        float nearest = kRange * kRange;
        bool found = false;
        for (uint32_t i = 0; i < count; ++i) {
            const uint8_t* entry = cases + i * kCaseSize;
            const float* at = &Field<float>(entry, 0);
            const float dx = at[0] - place[0], dy = at[1] - place[1], dz = at[2] - place[2];
            const float squared = dx * dx + dy * dy + dz * dz;
            if (squared <= nearest &&
                Counts(Field<uint32_t>(entry, kCaseId), Field<uint32_t>(entry, kCaseId + 4))) {
                nearest = squared;
                found = true;
            }
        }
        return found ? std::sqrt(nearest) : -1.0f;
    }

    void Tick() {
        const uint8_t* clock = *g_clock.get();
        if (clock == nullptr) {
            return;
        }
        const double now = Field<double>(clock, kClockSeconds);
        const float step = static_cast<float>(now - g_lastClock);
        g_lastClock = now;
        uint8_t* player = PlayerEntity();
        if (player == nullptr || step <= 0.0f || step > kMaxStep) {
            return;
        }
        Sound::Hold(kBeep);
        const float distance = Fold::Out() ? Nearest(&Field<float>(player, kEntityPosition)) : -1.0f;
        if (distance < 0.0f) {
            g_wait = 0.0f;
            return;
        }
        g_wait -= step;
        if (g_wait > 0.0f) {
            return;
        }
        Sound::Play(kBeep, kFoleyPlayer);
        g_wait = 1.0f / (kFastest - (kFastest - kSlowest) * distance / kRange);
        if (!g_logged) {
            g_logged = true;
            FCSE::Logf("receiver: a case %.0f m away, beeping", distance);
        }
    }

    void __fastcall OnUpdate(void* game, void* unused) {
        g_originalUpdate(game, unused);
        Tick();
    }
}

bool Install() {
    bool hooked = g_update && g_getTerminal && g_clock && g_entitySystem && g_getEntity && g_destroyHandle && g_free &&
                  g_locator && Engine::Found() && Sound::Install();
    if (hooked) {
        g_manager = *reinterpret_cast<uint8_t* const* const*>(g_locator.get() + kLocatorManager);
        hooked = FCSE::ApiPointer()->Hook(reinterpret_cast<void*>(g_update.address()), reinterpret_cast<void*>(&OnUpdate),
                                          reinterpret_cast<void**>(&g_originalUpdate));
    }
    FCSE::Logf("receiver: %s", hooked ? "beeps for diamond cases within 50 m while the map is out"
                                      : "a site was not found in this build, no diamond receiver");
    return hooked;
}

}
