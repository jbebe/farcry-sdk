// The local player's body and look, and entities by id.
#pragma once

#include <cstdint>

namespace DialogSystem::World {

// False, and logged, when something needed was not found in this build.
bool Install();

// The entity with id `id` as a proxy the caller owns a reference on (Dunia::CEntityProxy::DecRef it),
// or null.
void* Acquire(uint64_t id);

// The local player's entity and pawn, or null outside a world.
void* PlayerEntity();
void* PlayerPawn();

// The player's look, in degrees: yaw as the entity's own (0 facing +Y, left positive), pitch up
// positive.
bool Look(float* yaw, float* pitch);
bool SetLook(float yaw, float pitch);

}
