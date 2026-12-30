// The engine's objects and code, read by offset.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace Flashlight {

template <typename T>
T& Field(uint8_t* object, ptrdiff_t offset) {
    return *reinterpret_cast<T*>(object + offset);
}

inline const float* Vec3(const uint8_t* object, ptrdiff_t offset) {
    return reinterpret_cast<const float*>(object + offset);
}

inline void SetVec3(uint8_t* object, ptrdiff_t offset, const float* value) {
    std::copy_n(value, 3, &Field<float>(object, offset));
}

}
