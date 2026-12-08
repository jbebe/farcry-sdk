// What the mod did, told to whoever listens on FCSE's combat channel, as DevTools' combat log does.
#pragma once

#include "fcse_api.h"

#include <cstdarg>

namespace OutpostOverhaul {

// Sends the line and never logs it: with no listener it is gone.
inline void Report(const char* format, ...) {
    char line[1024];
    va_list args;
    va_start(args, format);
    const int length = FCSE::FormatLine(line, format, args);
    va_end(args);
    if (length >= 0) {
        FCSE::ApiPointer()->Send("combat", line, static_cast<size_t>(length) + 1);
    }
}

}
