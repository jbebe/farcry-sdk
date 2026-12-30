// Aim toggle: a tap on aim stays in the sights, or at the map's monocular, until the next press;
// holding aims while held.
//
// From FC2JackalFix (MIT, (c) 2026 Joshhhuaaa, TGP482) source/input/inputtoggles.ixx, its aim half,
// for mouse and pad alike. In the player controller: the ironsight press and release handlers, the
// release skipping the bit clear while latched, and the drop, as the action map changes, of actions
// no longer in it. The monocular, not in the source mod, has two signals of its own: the lowering
// one is kept from the state machine while latched, and the monocular's holster ends that latch.
#include "fcse_api.h"

#include <windows.h>

#include <cstdint>

namespace {
    // Player controller -> pawn -> state block, whose flags for what this frame asked for are
    // cleared every frame.
    constexpr ptrdiff_t kControllerPawn = 0x20;
    constexpr ptrdiff_t kPawnStateBlock = 0x10;
    constexpr ptrdiff_t kInputStateFlags = 0x144;
    constexpr uint8_t kIronsightFlag = 0x08;

    // A press shorter than this latches.
    constexpr ULONGLONG kTapMilliseconds = 250;

    // Into the matches: the release's call, and the join past its bit clear.
    constexpr ptrdiff_t kReleaseCall = 2;
    constexpr ptrdiff_t kReleaseJoin = 11;

    // Into the signal's match: its epilogue.
    constexpr ptrdiff_t kSignalJoin = 24;

    constexpr uint32_t kDrawMonocular = FCSE::Crc32("draw_monocular");
    constexpr uint32_t kHolsterMonocular = FCSE::Crc32("holster_monocular");

    // Before OR byte [EAX+4],8.
    FCSE::Relocation<uint8_t*> g_press{
        FCSE::Pattern("E8 ?? ?? ?? ?? 80 48 04 08 5F 5E 83 C4 10 C2 08 00")};

    // Before AND byte [EAX+4],0F7h.
    FCSE::Relocation<uint8_t*> g_release{
        FCSE::Pattern("75 11 E8 ?? ?? ?? ?? 80 60 04 F7 5F 5E 83 C4 10 C2 08 00")};

    // AL is whether ironsight is bound in the new action map.
    FCSE::Relocation<uint8_t*> g_mapDrop{
        FCSE::Pattern("84 C0 75 0C 8B 4E 20 E8 ?? ?? ?? ?? 80 60 04 F7")};

    // The signal handler's pass to the state machine; EDI points at the signal.
    FCSE::Relocation<uint8_t*> g_signal{
        FCSE::Pattern("8B 17 51 8B C4 89 10 8B 4E 20 8B 01 8B 50 78 FF D2 8B C8 E8 ?? ?? ?? ?? "
                      "5F 5E 83 C4 10 C2 08 00")};

    // Lowers the map's monocular, whatever asked for it.
    FCSE::Relocation<uint8_t*> g_holster{
        FCSE::Pattern("83 EC 50 57 8B F9 80 BF D9 02 00 00 00 0F 84")};

    bool g_enabled = false;

    // One button's latch.
    struct Latch {
        bool latched = false;
        bool pressActive = false;
        bool pressedWhileLatched = false;
        ULONGLONG pressTime = 0;

        void Drop() {
            latched = false;
            pressActive = false;
        }

        // A press while latched drops the latch, tap or hold.
        void Press() {
            if (!pressActive) {
                pressActive = true;
                pressTime = GetTickCount64();
                pressedWhileLatched = latched;
            }
        }

        // Whether to swallow this release. One with no press is a repeat, swallowed while latched.
        bool Release() {
            if (pressActive) {
                pressActive = false;
                latched = !pressedWhileLatched && GetTickCount64() - pressTime <= kTapMilliseconds;
            }
            return latched;
        }
    };

    Latch g_sights;
    Latch g_monocular;

    uintptr_t StateBlock(uintptr_t controller) {
        const uintptr_t pawn = *reinterpret_cast<uintptr_t*>(controller + kControllerPawn);
        return pawn == 0 ? 0 : *reinterpret_cast<uintptr_t*>(pawn + kPawnStateBlock);
    }

    void PressHandler(FCSE_MidHookContext* /*ctx*/) {
        if (g_enabled) {
            g_sights.Press();
        } else {
            g_sights.Drop();
        }
    }

    void ReleaseHandler(FCSE_MidHookContext* ctx) {
        if (!g_enabled) {
            g_sights.Drop();
        } else if (g_sights.Release()) {
            ctx->eip = g_release.address() + kReleaseJoin;
        }
    }

    // ESI is the controller.
    void MapDropHandler(FCSE_MidHookContext* ctx) {
        if (!g_sights.latched) {
            return;
        }

        const uintptr_t block = ctx->esi == 0 ? 0 : StateBlock(ctx->esi);
        if ((ctx->eax & 0xFF) == 0 || block == 0 ||
            (*reinterpret_cast<uint8_t*>(block + kInputStateFlags) & kIronsightFlag) == 0) {
            g_sights.Drop();
        }
    }

    // The monocular comes up and goes down on signals of its own, with no bit to keep.
    void SignalHandler(FCSE_MidHookContext* ctx) {
        const uint32_t signal = *reinterpret_cast<const uint32_t*>(ctx->edi);
        if (!g_enabled) {
            g_monocular.Drop();
        } else if (signal == kDrawMonocular) {
            g_monocular.Press();
        } else if (signal == kHolsterMonocular && g_monocular.Release()) {
            ctx->eip = g_signal.address() + kSignalJoin;
        }
    }

    // The map put away, or an action map without the monocular's release.
    void HolsterHandler(FCSE_MidHookContext* /*ctx*/) {
        g_monocular.Drop();
    }
}

void InstallAimToggle() {
    const FCSE_PluginAPI* api = FCSE::ApiPointer();

    if (!g_press || !g_release || !g_mapDrop || !g_signal || !g_holster) {
        api->Log("aim toggle: the ironsight handlers were not all found in this build - not "
                 "applied");
        return;
    }

    api->MidHook(g_press.get(), &PressHandler);
    api->MidHook(g_release.get() + kReleaseCall, &ReleaseHandler);
    api->MidHook(g_mapDrop.get(), &MapDropHandler);
    api->MidHook(g_signal.get(), &SignalHandler);
    api->MidHook(g_holster.get(), &HolsterHandler);
}

void __cdecl OnAimToggleChanged(const FCSE_SettingValue* value, void* /*userdata*/) {
    g_enabled = value->asCheckbox;
}
