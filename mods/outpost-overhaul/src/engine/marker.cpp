#include "engine/marker.h"

#include "engine/entity.h"
#include "engine/memory.h"
#include "fcse_api.h"

#include <windows.h>

namespace {
    using namespace OutpostOverhaul;

    // CMapElementComponent::ResetMarkerArchetype: __thiscall with the slot and the name, RET 8.
    using ResetMarkerArchetypeFn = void(__fastcall*)(void* marker, void* unused, uint32_t slot,
                                                     const EngineString* name);

    FCSE::Relocation<ResetMarkerArchetypeFn> g_resetMarkerArchetype{FCSE::Uplay(0x0004FB20)};

    // The component's class id, and in it the ten icon names.
    constexpr uint32_t kMapElementClass = FCSE::Crc32("CMapElementComponent");
    constexpr ptrdiff_t kNames = 0x10;
}

namespace OutpostOverhaul::Marker {

bool Install() {
    if (!g_resetMarkerArchetype) {
        FCSE::ApiPointer()->Log("marker: CMapElementComponent::ResetMarkerArchetype was not found in this build");
        return false;
    }
    return true;
}

void SetIcon(void* entity, unsigned slot, const char* name) {
    void* marker = Entity::Component(entity, kMapElementClass);
    if (marker == nullptr ||
        Field<EngineString>(marker, kNames + slot * sizeof(EngineString)).Equals(name)) {
        return;
    }
    const EngineString wanted = EngineString::Of(name);
    g_resetMarkerArchetype(marker, nullptr, slot, &wanted);
}

bool MapOverhaulLoaded() {
    static const bool loaded = GetModuleHandleW(L"MapOverhaul.dll") != nullptr;
    return loaded;
}

}
