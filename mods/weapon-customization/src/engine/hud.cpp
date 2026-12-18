// The registry slot that holds the main HUD, and the tried-reload byte its groups read.
#include "engine/hud.h"

#include "dunia/magma.h"
#include "fcse_api.h"

namespace {
    // The engine's registry object, a pointer in a global; its slot at +8 holds the main HUD's second base
    // while a HUD lives, which is this+0x74.
    FCSE::Relocation<uint8_t**> g_registry{FCSE::Uplay(0x016454D0)};
    constexpr ptrdiff_t kHudSlot = 0x08;
    constexpr ptrdiff_t kHudBase = 0x74;

    // Nonzero while the HUD hears R, the only time R sets it; and the byte a reload press sets, which the next
    // update of the HUD's groups reads.
    constexpr ptrdiff_t kListening = 0x80;
    constexpr ptrdiff_t kReloadTried = 0x264;
}

namespace WeaponCustomization::MainHud {

bool Install() {
    const bool found = g_registry && Dunia::magma::GenericObjectServer::InstancePointer &&
                       Dunia::magma::GenericObjectServer::FindGenericObject &&
                       Dunia::magma::GenericObject::GetTarget && Dunia::magma::Element::SetVisible;
    if (!found) {
        FCSE::Logf("hud: the HUD's registry slot or the Magma calls were not found in this build");
    }
    return found;
}

void ShowAsReload() {
    const uint8_t* registry = *g_registry.get();
    uint8_t* slot = registry != nullptr ? Dunia::Field<uint8_t*>(registry, kHudSlot) : nullptr;
    uint8_t* hud = slot != nullptr ? slot - kHudBase : nullptr;
    if (hud != nullptr && Dunia::Field<uint32_t>(hud, kListening) != 0) {
        Dunia::Field<uint8_t>(hud, kReloadTried) = 1;
    }
}

}
