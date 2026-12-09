// The local player, its pawn and what the pawn is doing.
#pragma once

#include <cstdint>

namespace Wristwatch::Player {

// False, and logged, when this build lacks the accessor or what the pawn's reads need.
bool Install();

// The player's terminal; null outside a session.
void* Local();
// The player's pawn, or null.
uint8_t* Pawn();
// The entity of the pawn, or null.
uint8_t* PawnEntity(uint8_t* pawn);

// The pawn's position, false with no entity.
bool Position(uint8_t* pawn, float out[3]);

bool Alive(uint8_t* pawn);
bool InVehicle(uint8_t* pawn);
// Whether the pawn is swimming.
bool Swimming(uint8_t* pawn);
// Whether a cutscene owns the camera.
bool CameraLocked();
// The pawn's inventory view, which the inventory calls take.
uint8_t* InventoryView(uint8_t* pawn);
// Sends the pawn's state machine a signal, by its name's hash.
void Signal(uint8_t* pawn, uint32_t signal);

}
