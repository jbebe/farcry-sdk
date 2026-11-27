// Machete swing: from a swing's start to its end, the hand is drawn over the machete's handle.
//
// The first-person arms and the weapon in hand are drawn in a near depth range, in front of the
// whole world. A melee swing's start, CWeaponFireMeleeStrategy::StartUse (Steam Dunia.dll
// 0x10154DD0, GOG 0x101543F0), takes the machete out of that range so its blade sinks into what it
// hits; StopUse (Steam 0x10154440, GOG 0x10153A60) puts it back. The arms stay in the near range,
// which always wins, so through the whole swing they cover the handle wherever the two overlap:
//
//     8B 4E 40      mov  ecx, [esi+40h]   ; the machete
//     6A 00         push 0                ; out of the near range
//     E8 ...        call CEquipmentBase::SetRenderInNearZ
//
// The fix pushes 1, so the machete stays in the arms' range and the two sort by depth as at rest.
// The blade is then drawn in front of whatever it hits rather than inside it.
#include "fcse_api.h"

#include <cstdint>

namespace {
    FCSE::Relocation<uint8_t*> g_swingStart{FCSE::Pattern(
        "83 EC 48 53 55 8B 6C 24 54 56 57 55 8B F1 E8 ?? ?? ?? ?? 8B 4E 40 6A 00 E8")};

    // The push's operand, 23 bytes into the match.
    constexpr ptrdiff_t kInNearRange = 23;
    constexpr uint8_t kStayInNearRange = 1;
}

void ApplyMacheteSwingFix() {
    const FCSE_PluginAPI* api = FCSE::ApiPointer();

    if (!g_swingStart) {
        api->Log("machete swing: the swing's start was not found in this build - not fixed");
        return;
    }

    if (api->Patch(g_swingStart.get() + kInNearRange, &kStayInNearRange, sizeof(kStayInNearRange))) {
        api->Log("machete swing drawn with the hand holding it");
    }
}
