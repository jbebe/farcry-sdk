// The game's string table, in the language it runs in.
#pragma once

#include <string>

namespace DialogSystem::Strings {

// False when the table was not found in this build.
bool Install();

// The string `key` of the table's `section`, or the key itself when the table lacks it.
std::wstring Localize(const char* section, const char* key);

}
