// Entities spawned from an archetype and removed again.
#include "engine/spawn.h"

#include "engine/memory.h"
#include "fcse_api.h"

#include <cstring>

namespace {
    // CEntitySystem::SpawnEntityFromArchetype(handle*, name*, layer*) and RemoveEntity(idLow, idHigh); the layer is
    // CMissionComponent's default one, a dword.
    using SpawnFn = void(__fastcall*)(void* system, void* unused, uint8_t** out, const void* name, const uint32_t* layer);
    using RemoveFn = void(__fastcall*)(void* system, void* unused, uint32_t idLow, uint32_t idHigh);
    using LayerFn = void(__cdecl*)(uint32_t* out);

    FCSE::Relocation<SpawnFn> g_spawn{FCSE::Uplay(0x004EAA80)};
    FCSE::Relocation<RemoveFn> g_remove{FCSE::Uplay(0x004EA390)};
    FCSE::Relocation<LayerFn> g_layer{FCSE::Uplay(0x00580A60)};

    // The game's own std::string layout: an allocator word, the text inline or a pointer, the size and the capacity.
    struct GameString {
        uint32_t allocator;
        char text[16];
        uint32_t size;
        uint32_t capacity;
    };
    static_assert(sizeof(GameString) == 0x1C);

    constexpr ptrdiff_t kEntityId = 0x08;

    void* System() {
        static void* const* instance = FCSE::Data<void*>(FCSE::Uplay(0x01644E80));
        return instance != nullptr ? *instance : nullptr;
    }
}

namespace Wristwatch::Spawn {

bool Install() {
    if (!g_spawn || !g_remove || !g_layer || FCSE::Data<void*>(FCSE::Uplay(0x01644E80)) == nullptr) {
        FCSE::ApiPointer()->Log("spawn: the entity system's calls were not found in this build");
        return false;
    }
    return true;
}

uint8_t* Archetype(const char* name) {
    void* system = System();
    const size_t length = std::strlen(name);
    if (system == nullptr || length >= sizeof(GameString::text)) {
        return nullptr;
    }
    GameString text = {};
    std::memcpy(text.text, name, length);
    text.size = static_cast<uint32_t>(length);
    text.capacity = sizeof(GameString::text) - 1;

    uint32_t layer = 0;
    g_layer(&layer);
    uint8_t* handle = nullptr;
    g_spawn(system, nullptr, &handle, &text, &layer);
    return handle;
}

void Remove(uint8_t* entity) {
    void* system = System();
    if (system != nullptr && entity != nullptr) {
        g_remove(system, nullptr, Field<uint32_t>(entity, kEntityId), Field<uint32_t>(entity, kEntityId + 4));
    }
}

}
