// Reading the engine's objects: fields, vtable slots, call targets, and its compiler's types.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace Dunia {

// The field of type T at `offset` into an engine object.
template <class T>
T& Field(const void* object, ptrdiff_t offset) {
    return *reinterpret_cast<T*>(const_cast<uint8_t*>(static_cast<const uint8_t*>(object)) +
                                 offset);
}

// The virtual function in `slot` of `object`'s vtable.
template <class Fn>
Fn Slot(const void* object, size_t slot) {
    return (*reinterpret_cast<Fn* const*>(object))[slot];
}

// Where the rel32 CALL at `call` goes.
template <class T>
T CallTarget(const uint8_t* call) {
    return reinterpret_cast<T>(call + 5 + Field<int32_t>(call, 1));
}

// A point or direction as the engine stores one.
struct Vec3 {
    float x;
    float y;
    float z;
};

// The engine's std::string or std::wstring: an allocator word, the text inline while its capacity
// is under 16 bytes, then its length and capacity.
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

    // A string the engine reads `text` from without copying it, and never frees.
    static EngineString Of(const Char* text, size_t length) {
        EngineString string{};
        string.text = text;
        string.length = static_cast<uint32_t>(length);
        string.capacity = (std::max)(string.length, kInline);
        return string;
    }

    const Char* Text() const { return capacity < kInline ? inlineText : text; }
};
static_assert(sizeof(EngineString<char>) == 0x1C, "the engine's own std::string");
static_assert(sizeof(EngineString<wchar_t>) == 0x1C, "the engine's own std::wstring");

// The engine's 4x4 matrix as rows: the right, ahead and up axes, then where it places a point.
struct Matrix44 {
    float right[4];
    float ahead[4];
    float up[4];
    float place[4];
};
static_assert(sizeof(Matrix44) == 0x40, "the engine's own 4x4 matrix");

}
