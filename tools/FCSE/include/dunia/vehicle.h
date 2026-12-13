// The vehicle a pawn is in, and who drives a wheeled one.
#pragma once

#include "fcse_api.h"

#include <cstdint>

namespace Dunia::CVehicle {

// The vehicle `pawn` is in, or null.
using GetCurrentVehicleFn = uint8_t*(__cdecl*)(const uint8_t* pawn);
inline FCSE::Relocation<GetCurrentVehicleFn> GetCurrentVehicle{FCSE::Uplay(0x000E7330)};

}

namespace Dunia::CPhysWheeledVehicleEntityImpl {

// Sets who drives the car.
using SetDriverFn = void(__fastcall*)(uint8_t* car, void* unused, int32_t driver);
inline FCSE::Relocation<SetDriverFn> SetDriver{FCSE::Pattern(
    "?? ?? ?? ?? ?? ?? 57 8B F1 E8 ?? ?? ?? ?? 83 FF 02 75 1F 8B 86 84 01 00 00 8B 48 24 C6 41 3D "
    "01")};

}
