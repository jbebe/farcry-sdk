// The engine's scope swap, kept from the player's gun. See hires_scope.h.
#include "engine/hires_scope.h"

#include "engine/memory.h"
#include "fcse_api.h"

namespace {
    using AimingOverhaul::Field;

    // CFCXWeapon::ShowHiResScope(bool): __thiscall, RET 4.
    using ShowFn = void(__fastcall*)(uint8_t* weapon, void* unused, uint32_t show);
    FCSE::Relocation<ShowFn> g_show{FCSE::Uplay(0x006D3B80)};
    ShowFn g_original = nullptr;

    // In the weapon, whether its sight picture is shown, as the swap keeps it.
    constexpr ptrdiff_t kShown = 0x84;

    AimingOverhaul::HiResScope::KeptFn g_kept = nullptr;
    // The weapon kept from the swap, its parts as for a scope that is down.
    uint8_t* g_held = nullptr;

    void __fastcall ShowDetour(uint8_t* weapon, void* unused, uint32_t show) {
        if (g_kept(weapon)) {
            // A weapon newly kept gets its parts back, if the engine had its sight picture up.
            if (weapon != g_held) {
                g_original(weapon, unused, 0);
                g_held = weapon;
            }
            Field<uint8_t>(weapon, kShown) = static_cast<uint8_t>(show & 0xFF);
            return;
        }
        // The engine swaps only on a change, so a weapon let go while its scope is up is marked down
        // first, to be swapped in.
        if (weapon == g_held) {
            g_held = nullptr;
            Field<uint8_t>(weapon, kShown) = 0;
        }
        g_original(weapon, unused, show);
    }
}

bool AimingOverhaul::HiResScope::Install(KeptFn kept) {
    if (!g_show) {
        FCSE::ApiPointer()->Log("scope swap: CFCXWeapon::ShowHiResScope was not found in this build");
        return false;
    }
    g_kept = kept;
    if (!Hook(g_show.address(), &ShowDetour, &g_original)) {
        FCSE::ApiPointer()->Log("scope swap: CFCXWeapon::ShowHiResScope could not be hooked");
        return false;
    }
    return true;
}
