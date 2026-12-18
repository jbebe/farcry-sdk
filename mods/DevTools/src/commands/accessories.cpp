#include "commands/accessories.h"

namespace {
    // Weapon Customization's dealer items.
    constexpr const char* kItems[] = {
        "nato suppressor", "soviet suppressor", "nato holo sight",   "soviet holo sight",
        "nato laser",      "soviet laser",      "nato scope mount", "soviet scope mount",
    };
}

namespace DevTools::Accessories {

std::span<const char* const> All() { return kItems; }

}
