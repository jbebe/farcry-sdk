// Entities by id, and the local player's body and look.
#pragma once

#include <cstdint>

namespace DialogSystem::World {

struct Vec3 {
    float x, y, z;
};

// False, and logged, when something needed was not found in this build.
bool Install();

// The entity with id `id` as a holder the caller owns a reference on, or null. Pass it to Release.
void* Acquire(uint64_t id);
void Release(void*& ref);

// The entity a holder names, or null once it has gone away.
void* Of(void* ref);

Vec3 Position(void* entity);

// The local player's entity and pawn, or null outside a world.
void* PlayerEntity();
void* PlayerPawn();

// The player's look, in degrees: yaw as the entity's own (0 facing +Y, left positive), pitch up
// positive.
bool Look(float* yaw, float* pitch);
bool SetLook(float yaw, float pitch);

}
