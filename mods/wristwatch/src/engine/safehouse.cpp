// The safehouses the player has unlocked.
#include "engine/safehouse.h"

#include "engine/entity.h"
#include "engine/memory.h"
#include "fcse_api.h"

namespace {
    using Wristwatch::Field;
    namespace Entity = Wristwatch::Entity;

    // The component class's lazy registration, which stock code runs while its id is still zero.
    using RegisterFn = void(__fastcall*)(void* unused);

    FCSE::Relocation<RegisterFn> g_register{FCSE::Uplay(0x00657CA0)};
    const uint8_t* const* g_manager = nullptr;
    const uint32_t* g_registered = nullptr;
    const uint32_t* g_classId = nullptr;

    // The region manager's proxy array and count, a proxy's entity, and the component's locked byte.
    constexpr ptrdiff_t kManagerProxies = 0x4C;
    constexpr ptrdiff_t kManagerCount = 0x50;
    constexpr ptrdiff_t kProxyEntity = 0x0C;
    constexpr ptrdiff_t kComponentLocked = 0x11;
}

namespace Wristwatch::Safehouse {

bool Install() {
    g_manager = FCSE::Data<const uint8_t*>(FCSE::Uplay(0x0164A100));
    g_registered = FCSE::Data<uint32_t>(FCSE::Uplay(0x016496CC));
    g_classId = FCSE::Data<uint32_t>(FCSE::Uplay(0x016496DC));
    if (g_manager == nullptr || g_registered == nullptr || g_classId == nullptr || !g_register || !Entity::Install()) {
        FCSE::ApiPointer()->Log("safehouse: the region manager or the safehouse component was not found in this build");
        return false;
    }
    return true;
}

bool AnyUnlocked() {
    uint8_t* manager = g_manager != nullptr ? const_cast<uint8_t*>(*g_manager) : nullptr;
    uint8_t* const* proxies = manager != nullptr ? Field<uint8_t* const*>(manager, kManagerProxies) : nullptr;
    if (proxies == nullptr) {
        return false;
    }
    if (*g_registered == 0) {
        g_register(nullptr);
    }
    if (*g_classId == 0) {
        return false;
    }
    const uint32_t count =Field<uint32_t>(manager, kManagerCount);
    for (uint32_t i = 0; i < count; ++i) {
        uint8_t* entity = proxies[i] != nullptr ? Field<uint8_t*>(proxies[i], kProxyEntity) : nullptr;
        uint8_t* component = entity != nullptr ? Entity::Component(entity, *g_classId) : nullptr;
        if (component != nullptr && Field<uint8_t>(component, kComponentLocked) == 0) {
            return true;
        }
    }
    return false;
}

}
