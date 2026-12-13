// The engine's Lua 4 state: run a chunk in it, and give it C functions of our own.
#include "engine/lua.h"

#include "dunia/lua.h"
#include "fcse_api.h"

namespace {
    using PushCClosureFn = void(__cdecl*)(void* state, Dunia::lua_CFunction function, int upvalues);
    using SetGlobalFn = void(__cdecl*)(void* state, const char* name);

    FCSE::Relocation<PushCClosureFn> g_pushCClosure{FCSE::Uplay(0x002C4D90)};
    FCSE::Relocation<SetGlobalFn> g_setGlobal{FCSE::Uplay(0x002AB270)};

    constexpr char kChunk[] = "wildlife-overhaul";
}

namespace WildlifeOverhaul::Lua {

bool Found() {
    return Dunia::GetScriptSystem && Dunia::CScriptSystem::ExecuteBuffer && g_pushCClosure &&
           g_setGlobal;
}

bool Run(const std::string& code, const char* name, Dunia::lua_CFunction function) {
    void* scripts = Dunia::GetScriptSystem();
    if (scripts == nullptr) {
        return false;
    }
    // The script system's first member is its lua_State.
    void* state = *static_cast<void**>(scripts);
    g_pushCClosure.get()(state, function, 0);
    g_setGlobal.get()(state, name);
    return Dunia::CScriptSystem::ExecuteBuffer(scripts, nullptr, code.c_str(), code.size(), kChunk);
}

}
