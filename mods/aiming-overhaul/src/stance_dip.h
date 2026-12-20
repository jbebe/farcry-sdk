// The gun's dip with a crouch or a stand: down and tipped down on crouching, lifted a little on
// standing, on springs, at the hip, down the sights and down a scope.
#pragma once

#include "body.h"

#include <cstdint>

namespace AimingOverhaul::StanceDip {

// Game thread, once a frame, before the body follows. Nothing is struck without a gun `carried`.
void Update(uint8_t* pawn, float seconds, bool carried);

// How far the arms and gun are moved this frame, outside the stillness a scope is held to the eye by.
Body::Offset Posed();

}
