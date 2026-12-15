// A gun's CGraphicComponent: the models it draws, and the three places the engine sets whether each
// one is drawn.
#include "engine/graphic.h"

#include "dunia/entity.h"
#include "fcse_api.h"

namespace {
    namespace Graphic = WeaponCustomization::Graphic;
    using Dunia::CGraphicComponent::ModelDetailName;

    Graphic::WantFn g_want = nullptr;
    Graphic::MadeFn g_made = nullptr;
    Dunia::CGraphicComponent::SetObjectVisibleFn g_originalSetObjectVisible = nullptr;
    Dunia::CGraphicComponent::FinalizeLoadFn g_originalFinalizeLoad = nullptr;
    Dunia::CGraphicComponent::SetVisibilityNodesFn g_originalSetVisibilityNodes = nullptr;

    bool __fastcall SetObjectVisibleDetour(uint8_t* component, void* unused, uint32_t index, bool visible) {
        const int want = g_want(component, ModelDetailName(component, index), true);
        return g_originalSetObjectVisible(component, unused, index, want >= 0 ? want != 0 : visible);
    }

    bool __fastcall FinalizeLoadDetour(uint8_t* component) {
        const bool result = g_originalFinalizeLoad(component);
        g_made(component);
        Graphic::Apply(component);
        return result;
    }

    void __fastcall SetVisibilityNodesDetour(uint8_t* component, void* unused, const void* nodes) {
        g_originalSetVisibilityNodes(component, unused, nodes);
        Graphic::Apply(component);
    }

    template <class Fn>
    bool Hook(const FCSE::Relocation<Fn>& target, void* detour, Fn* original) {
        return FCSE::ApiPointer()->Hook(reinterpret_cast<void*>(target.address()), detour,
                                        reinterpret_cast<void**>(original));
    }
}

namespace WeaponCustomization::Graphic {

bool Install(WantFn want, MadeFn made) {
    using namespace Dunia::CGraphicComponent;
    if (!SetObjectVisible || !FinalizeLoad || !SetVisibilityNodes) {
        FCSE::Logf("graphic: a CGraphicComponent call was not found in this build");
        return false;
    }
    g_want = want;
    g_made = made;
    const bool hooked =
        Hook(SetObjectVisible, reinterpret_cast<void*>(&SetObjectVisibleDetour), &g_originalSetObjectVisible) &&
        Hook(FinalizeLoad, reinterpret_cast<void*>(&FinalizeLoadDetour), &g_originalFinalizeLoad) &&
        Hook(SetVisibilityNodes, reinterpret_cast<void*>(&SetVisibilityNodesDetour), &g_originalSetVisibilityNodes);
    if (!hooked) {
        FCSE::Logf("graphic: a CGraphicComponent call could not be hooked");
    }
    return hooked;
}

void Apply(uint8_t* component) {
    const auto count = Dunia::Field<uint32_t>(component, Dunia::CGraphicComponent::kModelCount);
    for (uint32_t index = 0; index < count; ++index) {
        const int want = g_want(component, ModelDetailName(component, index), false);
        if (want >= 0) {
            g_originalSetObjectVisible(component, nullptr, index, want != 0);
        }
    }
}

}
