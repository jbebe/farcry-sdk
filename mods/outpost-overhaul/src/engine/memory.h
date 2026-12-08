// The engine's objects, read by offset, its strings, and hooking its functions.
#pragma once

#include "fcse_api.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace OutpostOverhaul {

template <class T>
T Read(const void* object, ptrdiff_t offset) {
    T value;
    std::memcpy(&value, static_cast<const uint8_t*>(object) + offset, sizeof(T));
    return value;
}

template <class T>
T& Field(void* object, ptrdiff_t offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(object) + offset);
}

// MSVC's std::string as this build lays it out.
struct EngineString {
    static constexpr uint32_t kInline = 16;

    void* allocator;
    union {
        char inlineText[kInline];
        const char* text;
    };
    uint32_t length;
    uint32_t capacity;

    // A string the engine reads `text` from, without copying it.
    static EngineString Of(const char* text) {
        EngineString string{};
        string.text = text;
        string.length = static_cast<uint32_t>(std::strlen(text));
        string.capacity = std::max(string.length, kInline);
        return string;
    }

    const char* Text() const { return capacity < kInline ? inlineText : text; }

    bool Equals(const char* other) const {
        return std::strlen(other) == length && std::memcmp(Text(), other, length) == 0;
    }
};
static_assert(sizeof(EngineString) == 0x1C);

// Hooks the engine function `site`, keeping what it called in `original`. False when the function
// was not found, which is not logged here, or when FCSE refused it, which FCSE logs.
template <class Fn>
bool Hook(const FCSE::Relocation<Fn>& site, Fn detour, Fn* original) {
    return site && FCSE::ApiPointer()->Hook(reinterpret_cast<void*>(site.address()),
                                            reinterpret_cast<void*>(detour), reinterpret_cast<void**>(original));
}

}
