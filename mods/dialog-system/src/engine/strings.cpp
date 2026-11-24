// CStringTableMgr::Localize, as mods/inventory-overhaul calls it.
#include "engine/strings.h"

#include "engine/memory.h"
#include "fcse_api.h"

#include <cstring>
#include <cwchar>

namespace DialogSystem::Strings {

namespace {
    using LocalizeFn = const wchar_t*(__fastcall*)(void* table, void* unused, const EngineString<char>* section,
                                                   const EngineString<char>* key, uint32_t file);

    // CStringTableMgr::Localize and its singleton, and the id of the strings' file every page passes,
    // a constant in the image.
    FCSE::Relocation<LocalizeFn> g_localize{FCSE::Uplay(0x004D1E40)};
    FCSE::Relocation<void* const*> g_table{FCSE::Uplay(0x01644778)};
    constexpr uint32_t kStringFile = 0x079C5159;
}

bool Install() { return g_localize && g_table; }

std::wstring Localize(const char* section, const char* key) {
    const size_t keyLength = std::strlen(key);
    void* table = g_table ? *g_table.get() : nullptr;
    const wchar_t* text = nullptr;
    if (table != nullptr) {
        const auto sectionString = EngineString<char>::Of(section, std::strlen(section));
        const auto keyString = EngineString<char>::Of(key, keyLength);
        text = g_localize(table, nullptr, &sectionString, &keyString, kStringFile);
    }
    // The table gives a key it lacks as a space.
    return text != nullptr && std::wcscmp(text, L" ") != 0 ? text : std::wstring(key, key + keyLength);
}

}
