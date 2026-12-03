// Lines for the combat channel, which DevTools writes to its combat log when launched with -combatlog.
#pragma once

#include "fcse_api.h"

#include <cstdarg>

namespace CombatOverhaul {

// FCSE::Sendf on the combat channel, without its fcse.log fallback.
inline void CombatLog(const char* format, ...) {
    const FCSE_PluginAPI* api = FCSE::ApiPointer();
    if (api == nullptr) {
        return;
    }

    char line[1024];
    va_list args;
    va_start(args, format);
    const int length = FCSE::FormatLine(line, format, args);
    va_end(args);
    if (length >= 0) {
        api->Send("combat", line, static_cast<size_t>(length) + 1);
    }
}

}
