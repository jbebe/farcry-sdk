// Input: the listener of the game's named input signals.
#pragma once

#include "fcse_api.h"

#include <cstddef>
#include <cstdint>

namespace Dunia {

// The listener that answers the game's named input signals; `signal` points to the signal's
// CRC-32, and the result is true when the signal was handled.
using GameSignalDispatchFn = bool(__fastcall*)(void* listener, void* unused, uint32_t* signal,
                                               void* context);
inline FCSE::Relocation<GameSignalDispatchFn> GameSignalDispatch{FCSE::Pattern(
    "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 53 55 56 57 8B F9 75 ?? 83 C8 01 A3 ?? ?? ?? ?? C7 05 ?? ?? ?? "
    "?? ?? ?? ?? ?? A8 02 75 ?? 83 C8 02 A3 ?? ?? ?? ?? C7 05 ?? ?? ?? ?? 78 D9 03 A7")};

// Its second instruction, where a mid-hook still finds the signal at [esp+4].
inline constexpr ptrdiff_t kGameSignalDispatchSecondInstruction = 5;

}
