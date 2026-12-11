// Entities, and holding onto one across frames through the engine's reference holder, a CEntityProxy.
#pragma once

#include <cstdint>
#include <optional>

namespace OutpostOverhaul::Entity {

// False, and logged, when this build lacks anything below.
bool Install();

// The entity with id `id`, as a holder the caller owns a reference on, or null. Pass it to Release.
void* Acquire(uint64_t id);

// Takes one more reference on a holder the engine handed out.
void AddRef(void* holder);

// Drops one reference and clears `holder`, destroying the holder if it was the last.
void Release(void*& holder);

// The entity a holder names, or null once it has gone away.
void* Of(const void* holder);

uint64_t Id(const void* entity);

// The entity's world position: its three floats, and x and y.
const float* Where(const void* entity);
void Position(const void* entity, float& x, float& y);

// The entity's component of the class with id `classId`, the CRC-32 of its name, or of a class derived
// from it, or null.
void* Component(void* entity, uint32_t classId);

// The health in the entity's counters component, if it has one.
std::optional<float> Health(void* entity);

// Whether the entity's pawn sits in a vehicle; false for an entity that is no pawn.
bool InVehicle(void* entity);

// A new entity of the archetype `name` in the layer `layer` names, unplaced, as a holder the caller
// owns a reference on, or null.
void* Spawn(const char* name, const uint32_t* layer);

// Puts the entity at x, y, z turned by `rotation`, a quaternion the engine reads 16-byte aligned.
void Place(void* entity, float x, float y, float z, const void* rotation);

// Takes a spawned entity out of the world.
void Remove(uint64_t id);

}
