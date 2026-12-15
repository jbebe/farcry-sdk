// The player's idle animation held off. See idle_breaker.h.
#include "engine/idle_breaker.h"

#include "dunia/player.h"
#include "engine/aim.h"
#include "engine/memory.h"
#include "engine/pawn.h"
#include "fcse_api.h"

namespace {
    using AimingOverhaul::Field;

    // The pawn data's idle countdown, run each frame with the frame's seconds: __thiscall, RET 4.
    using CountdownFn = void(__fastcall*)(uint8_t* data, void* unused, float seconds);
    FCSE::Relocation<CountdownFn> g_countdown{FCSE::Uplay(0x00080B40)};
    CountdownFn g_original = nullptr;

    // In the pawn data: the most seconds the countdown starts from, the seconds left (nought for a
    // pawn without one), and the state machine's driver.
    constexpr ptrdiff_t kMostSeconds = 0x4B8;
    constexpr ptrdiff_t kSecondsLeft = 0x4BC;
    constexpr ptrdiff_t kDriver = 0x4F8;

    // The state group the animation plays in, and the signal that ends it.
    constexpr uint32_t kBreakerGroup = FCSE::Crc32("IdleCycleBreaker");
    constexpr uint32_t kAbort = FCSE::Crc32("abort");
    static_assert(kBreakerGroup == 0x1D238520u && kAbort == 0xFAB5B424u);

    AimingOverhaul::IdleBreaker::HeldFn g_held = nullptr;

    void __fastcall CountdownDetour(uint8_t* data, void* unused, float seconds) {
        uint8_t* pawn = AimingOverhaul::Aim::PlayerPawn();
        if (pawn != nullptr && data == AimingOverhaul::Pawn::Data(pawn) && g_held()) {
            float& left = Field<float>(data, kSecondsLeft);
            if (left != 0.0f) {
                left = Field<float>(data, kMostSeconds);
            }
            uint8_t* driver = data + kDriver;
            if (Dunia::CGOStateMachineDriver::BelongsToGroup(driver, nullptr, &kBreakerGroup)) {
                Dunia::CGOStateMachineDriver::Signal(driver, nullptr, kAbort);
            }
        }
        g_original(data, unused, seconds);
    }
}

bool AimingOverhaul::IdleBreaker::Install(HeldFn held) {
    if (!g_countdown || !Dunia::CGOStateMachineDriver::BelongsToGroup || !Dunia::CGOStateMachineDriver::Signal) {
        FCSE::ApiPointer()->Log("idle breaker: the idle countdown was not found in this build");
        return false;
    }
    g_held = held;
    if (!Hook(g_countdown.address(), &CountdownDetour, &g_original)) {
        FCSE::ApiPointer()->Log("idle breaker: the idle countdown could not be hooked");
        return false;
    }
    return true;
}
