// The campaign state every feature reads: the difficulty, the local player, entities and the game clock.
#pragma once

#include <cstdint>

namespace CombatOverhaul::Game {

enum Difficulty { kUnknown = -1, kEasy, kNormal, kHardcore, kInfamous };

// The difficulty the campaign is played on, or kUnknown before the gameplay manager exists.
Difficulty CurrentDifficulty();

// The local player's entity, or null outside a session, and whether an entity is it.
void* PlayerEntity();
bool IsPlayerEntity(const void* entity);

// The entity a CEntityProxy holds, or null.
void* ProxyEntity(const void* proxy);

// The entity a component such as a CPawn or a counters component belongs to, or null.
void* EntityOf(void* component);

// The entity that owns a physics body, or null.
void* OwnerOf(uint8_t* body);

// An entity's 64-bit id, and its low half, which names a soldier in the logs; 0 for none.
uint64_t FullId(const void* entity);
uint32_t Id(const void* entity);

// An entity's world position and the way it faces, and the distance between two positions.
void Position(const void* entity, float position[3]);
void Forward(const void* entity, float forward[3]);
float Distance(const float a[3], const float b[3]);

// Whether this build's game clock was found, and the clock in seconds.
bool ClockFound();
double Now();

// Whether this build's CVehicle::GetCurrentVehicle was found, and the vehicle a pawn sits in, or null.
bool VehicleFound();
void* VehicleOf(void* pawn);

}
