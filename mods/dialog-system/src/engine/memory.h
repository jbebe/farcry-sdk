// Reading the engine's objects: a field by its offset, a virtual method by its slot, and a string.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace DialogSystem {

template <class T>
T Read(const void* object, ptrdiff_t offset) {
    T value;
    std::memcpy(&value, static_cast<const uint8_t*>(object) + offset, sizeof(T));
    return value;
}

// The virtual method at `slot` of `object`.
template <class Fn>
Fn Method(const void* object, size_t slot) {
    return reinterpret_cast<Fn>(Read<void* const*>(object, 0)[slot]);
}

// The engine's std::string or std::wstring: an allocator word, the text inline until it outgrows 16
// bytes, its length and its capacity.
template <class Char>
struct EngineString {
    static constexpr uint32_t kInline = 16 / sizeof(Char);

    void* allocator;
    union {
        Char inlineText[kInline];
        const Char* text;
    };
    uint32_t length;
    uint32_t capacity;

    // A string the engine reads `text` from, without copying it.
    static EngineString Of(const Char* text, size_t length) {
        EngineString string{};
        string.text = text;
        string.length = static_cast<uint32_t>(length);
        string.capacity = std::max(string.length, kInline);
        return string;
    }
};
static_assert(sizeof(EngineString<char>) == 0x1C, "the engine reads this as its own std::string");

}
