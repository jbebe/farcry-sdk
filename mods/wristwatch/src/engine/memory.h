// The engine's objects and code, read by offset.
#pragma once

#include <cstddef>
#include <cstdint>

namespace Wristwatch {

template <typename T>
T& Field(uint8_t* object, ptrdiff_t offset) {
    return *reinterpret_cast<T*>(object + offset);
}

inline const float* Vec3(const uint8_t* object, ptrdiff_t offset) {
    return reinterpret_cast<const float*>(object + offset);
}

}
