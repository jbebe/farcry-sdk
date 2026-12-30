// The player's pawn: its data, and the flags in it for what it wants and what it is doing.
#pragma once

#include "engine/memory.h"

#include <cstddef>
#include <cstdint>

namespace AimingOverhaul::Pawn {

// CPawnInputListener's pawn; CPawn's data; and in the data the desired and effective flags.
inline constexpr ptrdiff_t kListenerPawn = 0x20;
inline constexpr ptrdiff_t kData = 0x10;
inline constexpr ptrdiff_t kDesiredFlags = 0x144;
inline constexpr ptrdiff_t kEffectiveFlags = 0x2D4;
inline constexpr uint8_t kIronsight = 0x08;
inline constexpr uint8_t kSprint = 0x40;
// Also in the data, the effective look in radians, pitch up and yaw left, and the effective stance,
// one while crouched.
inline constexpr ptrdiff_t kEffectivePitch = 0x308;
inline constexpr ptrdiff_t kEffectiveYaw = 0x310;
inline constexpr ptrdiff_t kEffectiveStance = 0x374;
inline constexpr int32_t kCrouched = 1;
// Also in the data, the inventory view.
inline constexpr ptrdiff_t kInventory = 0x4F0;

inline uint8_t* Data(uint8_t* pawn) {
    return Field<uint8_t*>(pawn, kData);
}

// How much stamina and health the pawn has left, from nought to one; one where it has no such
// counter.
float Stamina(uint8_t* pawn);
float Health(uint8_t* pawn);

// The same health, read from the pawn's CFCXCountersComponentPlayer.
float HealthOf(uint8_t* counters);

// How far the camera is shaken off the look this frame, in radians, as a blast nearby shakes it.
float Shake(uint8_t* pawn);

// Whether the pawn sits in a vehicle, and whether it holds a gadget, the map or the monocular.
bool InVehicle(uint8_t* pawn);
bool GadgetOut(uint8_t* pawn);

// Whether the pawn is healing, with a syringe or a critical heal.
bool Healing(uint8_t* pawn);

// Whether the pawn's hands are at the gun: idle with it, reloading, firing or switching it, and not at
// a door, a computer or another of the game's own animations.
bool HandlingGun(uint8_t* pawn);

// Where the pawn stands in the world, or false where it has no entity.
bool Position(uint8_t* pawn, float out[3]);

// Turns `v`, in the body's own axes, into the world's, or false where the pawn has no entity.
bool ToWorld(uint8_t* pawn, const float v[3], float out[3]);

inline bool Crouched(uint8_t* pawn) {
    return Field<int32_t>(Data(pawn), kEffectiveStance) == kCrouched;
}

inline float Pitch(uint8_t* pawn) {
    return Field<float>(Data(pawn), kEffectivePitch);
}

inline bool Is(uint8_t* pawn, uint8_t flag) {
    return (Field<uint8_t>(Data(pawn), kEffectiveFlags) & flag) != 0;
}

// Lets go of the sights the player asked for, as releasing the aim key does, and asks for them
// again, as pressing it does.
inline void DropSights(uint8_t* pawn) {
    Field<uint8_t>(Data(pawn), kDesiredFlags) &= ~kIronsight;
}

inline void RaiseSights(uint8_t* pawn) {
    Field<uint8_t>(Data(pawn), kDesiredFlags) |= kIronsight;
}

}
