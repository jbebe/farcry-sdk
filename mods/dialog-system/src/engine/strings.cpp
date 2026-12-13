// The game's string table, as mods/inventory-overhaul calls it.
#include "engine/strings.h"

#include "dunia/game.h"

#include <cstring>
#include <cwchar>

namespace DialogSystem::Strings {

bool Install() { return static_cast<bool>(Dunia::CStringTableMgr::Localize); }

std::wstring Localize(const char* section, const char* key) {
    const size_t keyLength = std::strlen(key);
    const auto sectionString = Dunia::EngineString<char>::Of(section, std::strlen(section));
    const auto keyString = Dunia::EngineString<char>::Of(key, keyLength);
    const wchar_t* text = Dunia::CStringTableMgr::Text(sectionString, keyString);
    // The table gives a key it lacks as a space.
    return text != nullptr && std::wcscmp(text, L" ") != 0 ? text : std::wstring(key, key + keyLength);
}

}
