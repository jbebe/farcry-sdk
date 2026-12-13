// The engine's Lua 4.1 script system: running a chunk, and reading an argument of a Lua call.
#pragma once

#include "fcse_api.h"

#include <cstddef>

namespace Dunia {

// A C function Lua calls, taking its state and giving back how many results it left on the stack.
using lua_CFunction = int(__cdecl*)(void* state);

// The text of the string at stack `index` of `state`, or of a number made into one; null for any
// other value.
using lua_tostringFn = const char*(__cdecl*)(void* state, int index);
inline FCSE::Relocation<lua_tostringFn> lua_tostring{FCSE::Uplay(0x002AAD40)};

using GetScriptSystemFn = void*(__cdecl*)();
inline FCSE::Relocation<GetScriptSystemFn> GetScriptSystem{FCSE::Uplay(0x002A9760)};

}

namespace Dunia::CScriptSystem {

// Runs `length` bytes of `code` as a chunk named `chunk` (a default name for null); false when it
// raised an error.
using ExecuteBufferFn = bool(__fastcall*)(void* scripts, void* unused, const char* code,
                                          size_t length, const char* chunk);
inline FCSE::Relocation<ExecuteBufferFn> ExecuteBuffer{FCSE::Uplay(0x002A9FF0)};

}
