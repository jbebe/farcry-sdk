// Entities, and holding onto one safely.
//
// The engine hands out entities through reference holders rather than pointers, because an entity
// can be destroyed by a level load while something still names it. Anything that keeps an entity
// across frames has to hold a reference, and give it back.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>

namespace DevTools::Entity {

constexpr float kRadiansPerDegree = 0.0174532925f;

inline float Degrees(float radians) { return radians / kRadiansPerDegree; }

void Install();

// The entity with id `id`, as a holder the caller owns a reference on, or null. Pass it back to
// ReleaseRef.
void* AcquireRef(uint64_t id);

// The entity a camera monitor is focused on, as AcquireRef gives it. Null when the monitor has no
// focus.
void* AcquireFocusRef(void* monitor);

// Drops one reference and clears `ref`, destroying the holder if it was the last.
void ReleaseRef(void*& ref);

// Adds a reference for a callee that takes a holder by value and drops one of its own.
void AddRef(void* ref);

// The low half of the entity's id, as logs print it; 0 for no entity.
uint32_t Id(const void* entity);

// The yaw SetAngles takes for the way the entity faces now, in radians.
float Yaw(void* entity);

// The name an entity has from its archetype, as `weapons.Primary.AK47`, or "" for no entity.
const char* Name(const void* entity);

// The entity's component of the class `classId` (a CRC-32 of its name) without waiting on its pending
// job, or null.
void* Component(void* entity, uint32_t classId);

struct Health {
    float value;
    float max;
};

// The health in the entity's CFCXCountersComponent, the player's and a soldier's alike, if it has one,
// and in a CFCXCountersComponent itself.
std::optional<Health> HealthOf(void* entity);
std::optional<Health> CountersHealth(const void* counters);

// The entity's physics component, registering its class tag first, as the engine does on every
// fetch. Null if the entity has none.
void* PhysicsComponent(void* entity);

// Collision and gravity. Off is what lets something fly through the world.
void SetPhysicsEnabled(void* physics, bool enabled);

}
