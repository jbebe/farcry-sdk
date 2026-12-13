// The game's record of what is bound under an entity, written into saves and carried between worlds.
#include "engine/save.h"

#include "engine/entity.h"
#include "fcse_api.h"

#include <algorithm>
#include <cstdint>
#include <span>
#include <vector>

namespace {
    namespace Entity = Wristwatch::Entity;

    // SBindingHierarchyEntry::BuildFrom(entity proxy by value, mode, layer id, changed); it calls itself for each
    // bound child.
    using BuildFromFn = void(__fastcall*)(void* entry, void* unused, uint8_t* proxy, int mode, const void* layer,
                                          uint32_t changed);

    FCSE::Relocation<BuildFromFn> g_site{FCSE::Uplay(0x00598C30)};
    BuildFromFn g_original = nullptr;
    const char* g_archetype = nullptr;

    bool Kept(uint8_t* child) {
        uint8_t* entity = Entity::OfHandle(child);
        return entity == nullptr || !Entity::Named(entity, g_archetype);
    }

    void __fastcall BuildFromDetour(void* entry, void* unused, uint8_t* proxy, int mode, const void* layer,
                                    uint32_t changed) {
        uint8_t* entity = Entity::OfHandle(proxy);
        const std::span<uint8_t*> children = entity != nullptr ? Entity::Children(entity) : std::span<uint8_t*>();
        if (std::all_of(children.begin(), children.end(), Kept)) {
            g_original(entry, unused, proxy, mode, layer, changed);
            return;
        }
        // Moves the watches behind the count the walk takes, then puts the array back as it was.
        const std::vector<uint8_t*> before(children.begin(), children.end());
        const auto kept = std::stable_partition(children.begin(), children.end(), Kept);
        Entity::SetChildCount(entity, static_cast<uint32_t>(kept - children.begin()));
        g_original(entry, unused, proxy, mode, layer, changed);
        std::copy(before.begin(), before.end(), children.begin());
        Entity::SetChildCount(entity, static_cast<uint32_t>(children.size()));
    }
}

namespace Wristwatch::Save {

bool Install(const char* archetype) {
    const FCSE_PluginAPI* api = FCSE::ApiPointer();
    if (!g_site) {
        api->Log("save: SBindingHierarchyEntry::BuildFrom was not found in this build");
        return false;
    }
    g_archetype = archetype;
    return api->Hook(reinterpret_cast<void*>(g_site.address()), reinterpret_cast<void*>(&BuildFromDetour),
                     reinterpret_cast<void**>(&g_original));
}

}
