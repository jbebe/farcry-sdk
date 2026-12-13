// See docs/docs/engine-internals/first-person-aiming.md, "A scope's sight picture".
#include "engine/entity_name.h"

#include "engine/memory.h"

#include <cstddef>
#include <excpt.h>

namespace {
    using AimingOverhaul::Field;

    // The engine's std::string: its text inline up to 15 characters, beyond that through a pointer.
    struct EngineString {
        const void* proxy;
        char buffer[16];
        uint32_t size;
        uint32_t capacity;

        const char* Text() const {
            return capacity < sizeof(buffer) ? buffer : *reinterpret_cast<const char* const*>(buffer);
        }
    };
    static_assert(sizeof(EngineString) == 28, "the engine reads this as its own std::string");

    // CWeapon's entity, through the proxy at +0x08, and that entity's name.
    constexpr ptrdiff_t kWeaponProxy = 0x08;
    constexpr ptrdiff_t kEntityName = 0x10;
}

void AimingOverhaul::EntityName::Read(uint8_t* weapon, char (&name)[64]) {
    name[0] = '\0';
    __try {
        uint8_t* entity =
            weapon != nullptr ? AimingOverhaul::ProxyEntity(Field<uint8_t*>(weapon, kWeaponProxy))
                              : nullptr;
        const char* text =
            entity != nullptr ? Field<EngineString>(entity, kEntityName).Text() : nullptr;
        for (size_t i = 0; text != nullptr && i + 1 < sizeof(name) && text[i] != '\0'; i++) {
            name[i] = text[i];
            name[i + 1] = '\0';
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        name[0] = '\0';
    }
}
