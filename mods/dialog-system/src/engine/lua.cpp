// The engine's Lua 4.1. Every site is a function start the address library knows; their
// names are in docs/docs/engine-internals/lua-api-surface.md.
#include "engine/lua.h"

#include "dunia/lua.h"
#include "fcse_api.h"

#include <cstdlib>
#include <utility>
#include <vector>

namespace {
    using RegisterHelpersFn = void(__cdecl*)();
    using RegisterFunctionFn = void(__cdecl*)(const char* scope, const char* name,
                                              Dunia::lua_CFunction fn);
    using GetTopFn = int(__cdecl*)(void* state);
    using TagFn = int(__cdecl*)(void* state, int index);
    using PushStringFn = void(__cdecl*)(void* state, const char* text);

    // CDominoHelpers::RegisterEngineHelpers, which registers the engine's global helpers once the
    // script system exists, and the registration call it makes for each.
    FCSE::Relocation<RegisterHelpersFn> g_registerHelpersSite{FCSE::Uplay(0x00591120)};
    FCSE::Relocation<RegisterFunctionFn> g_registerFunction{FCSE::Uplay(0x002AA850)};
    FCSE::Relocation<GetTopFn> g_getTop{FCSE::Uplay(0x002AA9C0)};
    FCSE::Relocation<TagFn> g_tag{FCSE::Uplay(0x002AAC30)};
    FCSE::Relocation<PushStringFn> g_pushString{FCSE::Uplay(0x002AAF10)};

    constexpr int kNumber = 2;
    constexpr int kString = 3;
    constexpr char kChunk[] = "dialogsystem";

    RegisterHelpersFn g_originalRegisterHelpers = nullptr;
    std::vector<std::pair<const char*, Dunia::lua_CFunction>> g_functions;

    void __cdecl RegisterHelpersDetour() {
        g_originalRegisterHelpers();
        for (const auto& [name, fn] : g_functions) {
            g_registerFunction.get()(nullptr, name, fn);
        }
        FCSE::Logf("lua: registered %zu functions", g_functions.size());
    }
}

namespace DialogSystem::Lua {

bool Install() {
    if (!g_registerHelpersSite || !g_registerFunction || !g_getTop || !g_tag ||
        !Dunia::lua_tostring || !g_pushString || !Dunia::GetScriptSystem ||
        !Dunia::CScriptSystem::ExecuteBuffer) {
        FCSE::ApiPointer()->Log("lua: the script system was not found in this build");
        return false;
    }
    return FCSE::ApiPointer()->Hook(reinterpret_cast<void*>(g_registerHelpersSite.address()),
                                    reinterpret_cast<void*>(&RegisterHelpersDetour),
                                    reinterpret_cast<void**>(&g_originalRegisterHelpers));
}

void Add(const char* name, Dunia::lua_CFunction fn) { g_functions.emplace_back(name, fn); }

const char* String(void* state, int index) {
    if (index > g_getTop.get()(state)) {
        return nullptr;
    }
    const int tag = g_tag.get()(state, index);
    return tag == kString || tag == kNumber ? Dunia::lua_tostring(state, index) : nullptr;
}

uint64_t EntityId(void* state, int index) {
    const char* text = String(state, index);
    return text != nullptr ? std::strtoull(text, nullptr, 10) : 0;
}

void Push(void* state, const char* text) { g_pushString.get()(state, text); }

bool Run(const std::string& code) {
    void* scripts = Dunia::GetScriptSystem();
    return scripts != nullptr &&
           Dunia::CScriptSystem::ExecuteBuffer(scripts, nullptr, code.c_str(), code.size(), kChunk);
}

}
