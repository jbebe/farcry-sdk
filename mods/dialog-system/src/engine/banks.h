// The bark manager's list of bank numbers, which only a bank on it is ever loaded from.
#pragma once

#include <cstdint>

namespace DialogSystem::Banks {

// False, and logged, when the list was not found in this build.
bool Install();

// Puts `bank` on the list, as if SPBarkData.banklist named it. False before the list has loaded.
bool Add(uint32_t bank);

}
