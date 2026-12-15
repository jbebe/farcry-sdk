// The game's frame and world load, its clock, its game mode services and its string table.
#pragma once

#include "dunia/memory.h"
#include "fcse_api.h"

#include <cstddef>
#include <cstdint>

namespace Dunia::CXGame {

// Once a frame on the game thread.
using UpdateFn = void(__fastcall*)(void* game, void* unused);
inline FCSE::Relocation<UpdateFn> Update{FCSE::Uplay(0x0065AEA0)};

using UnloadWorldFn = void(__fastcall*)(void* game, void* unused);
inline FCSE::Relocation<UnloadWorldFn> UnloadWorld{FCSE::Uplay(0x00658AF0)};

}

namespace Dunia::CCryEngine {

using UpdateFn = void(__fastcall*)(void* engine, void* unused, uint32_t flags);
inline FCSE::Relocation<UpdateFn> Update{FCSE::Uplay(0x004CFC90)};

}

namespace Dunia::CTimer {

// The game's clock: its seconds, in a double, stand still while the game is paused.
inline constexpr ptrdiff_t kClockSeconds = 0x30;
// The seconds the last frame took, scaled by kScale, in a double.
inline constexpr ptrdiff_t kFrameSeconds = 0x38;
// The seconds the last frame took, unscaled and cut off at a longest frame, in a double.
inline constexpr ptrdiff_t kRealFrameSeconds = 0x40;
// A byte, set while the clock is stopped.
inline constexpr ptrdiff_t kStopped = 0x48;
// The speed of game time against real time, in a double.
inline constexpr ptrdiff_t kScale = 0x50;

// Where the game keeps its one CTimer.
inline FCSE::Relocation<uint8_t**> InstancePointer{FCSE::Uplay(0x01606360)};

// The game's one CTimer, or null before the game makes it.
inline uint8_t* Instance() {
    return InstancePointer ? *InstancePointer.get() : nullptr;
}

// The clock's seconds, or 0 where there is no timer yet.
inline double Seconds() {
    const uint8_t* timer = Instance();
    return timer != nullptr ? Field<double>(timer, kClockSeconds) : 0.0;
}

}

namespace Dunia::CGameModeManager {

// The service of the type `id` names, made when `create` is nonzero and it is not there; null for
// none.
using GetGameModeServiceFn = void*(__fastcall*)(void* manager, void* unused, const uint32_t* id,
                                                int32_t create);
inline FCSE::Relocation<GetGameModeServiceFn> GetGameModeService{FCSE::Uplay(0x004DBB80)};

// Where the game keeps its one manager.
inline FCSE::Relocation<void**> InstancePointer{FCSE::Uplay(0x01644D74)};

// The game's one manager, or null before the game makes it.
inline void* Instance() {
    return InstancePointer ? *InstancePointer.get() : nullptr;
}

// The service of the type `id` names, made if it is not there, or null.
inline void* Service(const uint32_t* id) {
    void* manager = Instance();
    return manager != nullptr && GetGameModeService ? GetGameModeService(manager, nullptr, id, 1)
                                                    : nullptr;
}

}

namespace Dunia::CFCXGameplayManager {

// The id of its service type, valid once ServiceIdBuilt reads nonzero; the game builds both the
// first time it asks for the service.
inline FCSE::Relocation<const uint32_t*> ServiceId{FCSE::Uplay(0x0164C33C)};
inline FCSE::Relocation<const uint32_t*> ServiceIdBuilt{FCSE::Uplay(0x0164C328)};

}

namespace Dunia::CStringTableMgr {

// The text of `key` in `section` of the strings file `file`; `section` and `key` are the engine's
// std::string.
using LocalizeFn = const wchar_t*(__fastcall*)(void* table, void* unused,
                                               const EngineString<char>* section,
                                               const EngineString<char>* key, uint32_t file);
inline FCSE::Relocation<LocalizeFn> Localize{FCSE::Uplay(0x004D1E40)};

// The id of the strings file every page of the game's own text is in.
inline constexpr uint32_t kStringFile = 0x079C5159;

// Where the game keeps its one string table.
inline FCSE::Relocation<void**> InstancePointer{FCSE::Uplay(0x01644778)};

// The game's one string table, or null before the game makes it.
inline void* Instance() {
    return InstancePointer ? *InstancePointer.get() : nullptr;
}

// The game's text for `key` in `section` of the strings file, or null.
inline const wchar_t* Text(const EngineString<char>& section, const EngineString<char>& key) {
    void* table = Instance();
    return table != nullptr && Localize ? Localize(table, nullptr, &section, &key, kStringFile)
                                        : nullptr;
}

}

namespace Dunia::CGameMessageBoxHelper {

// Where the game keeps its one message-box helper, the one Lua's CGameMessageBoxHelper_GetInstance gives.
inline FCSE::Relocation<uint8_t**> InstancePointer{FCSE::Uplay(0x0164C258)};

// The id of the floating tutorial hint up now, an int; kNoFloating when none is.
inline constexpr ptrdiff_t kActiveFloating = 0x18;
inline constexpr uint32_t kNoFloating = 0xFFFFFFFF;

// Whether a floating tutorial hint is up.
inline bool FloatingShown() {
    const uint8_t* helper = InstancePointer ? *InstancePointer.get() : nullptr;
    return helper != nullptr && Field<uint32_t>(helper, kActiveFloating) != kNoFloating;
}

}
