// The engine's Lua.
#include "engine/lua.h"

#include "fcse_api.h"

#include <cstring>

namespace {
    using GetScriptSystemFn = void*(__cdecl*)();
    using ExecuteBufferFn = bool(__thiscall*)(void* scripts, const char* code, size_t length, const char* chunk);

    FCSE::Relocation<GetScriptSystemFn> g_getScriptSystem{FCSE::Uplay(0x002A9760)};
    FCSE::Relocation<ExecuteBufferFn> g_executeBuffer{FCSE::Uplay(0x002A9FF0)};

    constexpr char kChunk[] = "wristwatch";
}

namespace Wristwatch::Lua {

bool Install() {
    if (!g_getScriptSystem || !g_executeBuffer) {
        FCSE::ApiPointer()->Log("lua: the script system was not found in this build");
        return false;
    }
    return true;
}

bool Run(const char* code) {
    if (!g_getScriptSystem || !g_executeBuffer) {
        return false;
    }
    void* scripts = g_getScriptSystem();
    return scripts != nullptr && g_executeBuffer(scripts, code, std::strlen(code), kChunk);
}

}
