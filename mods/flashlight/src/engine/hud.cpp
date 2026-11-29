// Magma objects a loaded UI package exports by name, and the calls the HUD drives its groups with.
// See docs/docs/magma-ui/engine-interop.md#driving-an-areas-timeline-from-code.
#include "engine/hud.h"

#include "fcse_api.h"

namespace {
    using FindGenericFn = void*(__thiscall*)(void* server, const uint32_t* id);
    using GenericTargetFn = void*(__thiscall*)(void* generic);
    using SetVisibleFn = void(__thiscall*)(void* element, int32_t visible);
    using SetTimeFn = uint8_t(__thiscall*)(void* area, uint32_t milliseconds, bool executeActions, bool flag);
    using SetPlayingFn = void(__thiscall*)(void* area, bool playing, bool flag);

    // CMagmaFacade::GetGenericObject<Keyframe>, whose second instruction loads the server singleton.
    FCSE::Relocation<uint8_t*> g_getKeyframe{FCSE::Uplay(0x00534500)};
    FCSE::Relocation<FindGenericFn> g_findGeneric{FCSE::Uplay(0x00AA6F60)};
    FCSE::Relocation<GenericTargetFn> g_genericTarget{FCSE::Uplay(0x00AA65C0)};
    FCSE::Relocation<SetVisibleFn> g_setVisible{FCSE::Uplay(0x00AB13F0)};
    FCSE::Relocation<SetTimeFn> g_setTime{FCSE::Uplay(0x00A973E0)};
    FCSE::Relocation<SetPlayingFn> g_setPlaying{FCSE::Uplay(0x00A973A0)};

    // `mov ecx, [<GenericObjectServer>]`, and where its operand sits.
    constexpr uint16_t kMovEcxMem = 0x0D8B;
    constexpr size_t kServerOperand = 0x06;
    // What a magma::GenericObject resolves to is reached through this offset in it.
    constexpr ptrdiff_t kGenericTarget = 0x0C;
    // magma::Area's milliseconds per frame.
    constexpr ptrdiff_t kAreaFrameTime = 0x18;

    // The two places the HUD sets its tried-reload flag: its input listener for the reload key, with
    // the listener in ECX, and CFCXMainHudUI::OnEvent for a CWeaponEventReload, with the HUD in ESI.
    FCSE::Relocation<uint8_t*> g_reloadKey{FCSE::Pattern(
        "83 79 10 00 74 15 8B 44 24 04 8B 15 ?? ?? ?? ?? 39 10 75 07 C6 81 F4 01 00 00 01 C2 08 00")};
    constexpr size_t kKeySetsFlag = 20;
    constexpr ptrdiff_t kHudListener = 0x70;
    FCSE::Relocation<uint8_t*> g_reloadEvent{
        FCSE::Pattern("83 C4 04 85 C0 74 0E 5F 5D C6 86 64 02 00 00 01 5E 5B C2 04 00")};
    constexpr size_t kEventSetsFlag = 9;
    // CFCXMainHudUI's fadeOutDelay.
    constexpr ptrdiff_t kFadeOutDelay = 0x250;

    void* const* g_server = nullptr;
    Flashlight::Hud::ShownFn g_onShown = nullptr;

    void Shown(uintptr_t hud) {
        g_onShown(*reinterpret_cast<const float*>(hud + kFadeOutDelay));
    }

    void OnReloadKey(FCSE_MidHookContext* ctx) {
        Shown(ctx->ecx - kHudListener);
    }

    void OnReloadEvent(FCSE_MidHookContext* ctx) {
        Shown(ctx->esi);
    }
}

namespace Flashlight::Hud {

void Install(ShownFn onShown) {
    const FCSE_PluginAPI* api = FCSE::ApiPointer();
    const uint8_t* getKeyframe = g_getKeyframe.get();
    if (getKeyframe == nullptr ||
        *reinterpret_cast<const uint16_t*>(getKeyframe + kServerOperand - 2) != kMovEcxMem ||
        !g_findGeneric || !g_genericTarget || !g_setVisible || !g_setTime || !g_setPlaying) {
        api->Log("hud: the Magma calls were not found in this build - no icon");
        return;
    }
    g_server = *reinterpret_cast<void* const* const*>(getKeyframe + kServerOperand);
    g_onShown = onShown;
    if (!g_reloadKey || !api->MidHook(g_reloadKey.get() + kKeySetsFlag, &OnReloadKey)) {
        api->Log("hud: R's show of the HUD could not be hooked - the icon never shows");
    }
    if (!g_reloadEvent || !api->MidHook(g_reloadEvent.get() + kEventSetsFlag, &OnReloadEvent)) {
        api->Log("hud: a reload's show of the HUD could not be hooked - the icon shows only on R");
    }
}

void* Find(uint32_t id) {
    void* server = g_server != nullptr ? *g_server : nullptr;
    auto* generic = server != nullptr ? static_cast<uint8_t*>(g_findGeneric(server, &id)) : nullptr;
    return generic != nullptr ? g_genericTarget(generic + kGenericTarget) : nullptr;
}

void SetVisible(void* element, bool visible) { g_setVisible(element, visible); }

void PlayFrom(void* area, int frame) {
    const uint16_t frameTime = *reinterpret_cast<const uint16_t*>(static_cast<uint8_t*>(area) + kAreaFrameTime);
    g_setTime(area, static_cast<uint32_t>(frameTime) * frame, true, false);
    g_setPlaying(area, true, false);
}

}
