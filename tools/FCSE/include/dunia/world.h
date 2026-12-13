// The world's environment, its weather, wind, time of day and sun, and the loaded world.
#pragma once

#include "dunia/memory.h"
#include "fcse_api.h"

#include <cstddef>
#include <cstdint>

namespace Dunia::CDynamicEnvironmentManager {

// How much of the weather is desert, a float.
inline constexpr ptrdiff_t kDesert = 0x258;
// The speed of time of day against game time, a float.
inline constexpr ptrdiff_t kTimeScale = 0x25C;
// The time of day in seconds since midnight, a float.
inline constexpr ptrdiff_t kSecondsFromMidnight = 0x260;
// The days that have passed, a uint32.
inline constexpr ptrdiff_t kCumulatedDays = 0x4EC;
// The sky, held inline in the manager.
inline constexpr ptrdiff_t kSky = 0x270;
// The sun's direction as a Vec3, Z up, inside the sky.
inline constexpr ptrdiff_t kSunDirection = 0x2B4;
// The wind's force, and its direction in degrees, as floats.
inline constexpr ptrdiff_t kWindForce = 0x3D8;
inline constexpr ptrdiff_t kWindDirection = 0x3DC;
// While above zero a script's storm override holds the storm clock still.
inline constexpr ptrdiff_t kStormOverrideWeight = 0x1CC;
// The storm's strength, a float.
inline constexpr ptrdiff_t kStormCurve = 0x484;
// The rain's target intensity, a float.
inline constexpr ptrdiff_t kRainTarget = 0x48C;
// A byte, set while it rains.
inline constexpr ptrdiff_t kRaining = 0x49C;
inline constexpr ptrdiff_t kRainDriftDirection = 0x4B0;

using ApplyWindToEnvironmentFn = void(__fastcall*)(void* manager);
inline FCSE::Relocation<ApplyWindToEnvironmentFn> ApplyWindToEnvironment{FCSE::Uplay(0x00118AE0)};

using UpdateRainFn = void(__fastcall*)(void* manager, void* unused, float delta, float windForce);
inline FCSE::Relocation<UpdateRainFn> UpdateRain{FCSE::Uplay(0x0011B480)};

// Where the game keeps its one environment manager.
inline FCSE::Relocation<uint8_t**> InstancePointer{FCSE::Uplay(0x00FE4174)};

// The game's one environment manager, or null before the game makes it.
inline uint8_t* Instance() {
    return InstancePointer ? *InstancePointer.get() : nullptr;
}

// The sun's height: the Z of its direction, or 0 where there is no manager yet.
inline float SunHeight() {
    const uint8_t* manager = Instance();
    return manager != nullptr ? Field<Vec3>(manager, kSunDirection).z : 0.0f;
}

}

namespace Dunia::CWorldDescriptor {

// The descriptor of the loaded world, made on first use.
using GetInstanceFn = uint8_t*(__cdecl*)();
inline FCSE::Relocation<GetInstanceFn> GetInstance{FCSE::Uplay(0x002A1480)};

}

namespace Dunia::CWorldDescriptorImpl {

// The name of the world the descriptor describes.
using GetNameFn = const char*(__fastcall*)(const uint8_t* descriptor);
inline FCSE::Relocation<GetNameFn> GetName{FCSE::Uplay(0x002A28C0)};

}
