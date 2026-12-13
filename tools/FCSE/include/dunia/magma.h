// Magma, the game's UI: generic objects by id, an element's visibility, a text, an area's time.
#pragma once

#include "dunia/memory.h"
#include "fcse_api.h"

#include <cstddef>
#include <cstdint>

namespace Dunia::magma::GenericObjectServer {

// Where the game keeps its one server.
inline FCSE::Relocation<void**> InstancePointer{FCSE::Uplay(0x00FE3F60)};

// The game's one server, or null before the game makes it.
inline void* Instance() {
    return InstancePointer ? *InstancePointer.get() : nullptr;
}

// The generic object `id` points to, or null.
using FindGenericObjectFn = void*(__fastcall*)(void* server, void* unused, const uint32_t* id);
inline FCSE::Relocation<FindGenericObjectFn> FindGenericObject{FCSE::Uplay(0x00AA6F60)};

}

namespace Dunia::magma::GenericObject {

// What a generic object resolves to is held from this offset in it; its resolving function takes
// that address and returns the target, or null.
inline constexpr ptrdiff_t kTargetHolder = 0x0C;
using GetTargetFn = void*(__fastcall*)(void* holder);
inline FCSE::Relocation<GetTargetFn> GetTarget{FCSE::Uplay(0x00AA65C0)};

// The target of the generic object named by `id`, or null.
inline void* Find(const uint32_t* id) {
    void* server = GenericObjectServer::Instance();
    if (server == nullptr) {
        return nullptr;
    }
    void* generic = GenericObjectServer::FindGenericObject(server, nullptr, id);
    return generic != nullptr ? GetTarget(static_cast<uint8_t*>(generic) + kTargetHolder) : nullptr;
}

}

namespace Dunia::magma::Element {

// The widget of the element: a Text element's magma::Text.
inline constexpr ptrdiff_t kWidget = 0x14;

using SetVisibleFn = void(__fastcall*)(void* element, void* unused, bool visible);
inline FCSE::Relocation<SetVisibleFn> SetVisible{FCSE::Uplay(0x00AB13F0)};

}

namespace Dunia::magma::Text {

// Sets the string and measures the text again.
using SetStringFn = void(__fastcall*)(void* text, void* unused,
                                      const EngineString<wchar_t>* string);
inline FCSE::Relocation<SetStringFn> SetString{FCSE::Uplay(0x00535560)};

}

namespace Dunia::magma::Area {

// The milliseconds one frame lasts, a uint16.
inline constexpr ptrdiff_t kFrameTime = 0x18;

using SetTimeFn = uint8_t(__fastcall*)(void* area, void* unused, uint32_t milliseconds,
                                       bool executeActions, bool flag);
inline FCSE::Relocation<SetTimeFn> SetTime{FCSE::Uplay(0x00A973E0)};

}
