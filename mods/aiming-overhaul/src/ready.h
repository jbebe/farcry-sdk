// The gun carried low in a sprint and kept low after it until the player fires or aims, then brought
// up, slower the heavier it is. The sprint and as long after it as the gun takes to come up hold it:
// it neither fires nor comes up to the sights. After that a press fires or aims at once, the gun
// coming up as it does.
#pragma once

#include "body.h"

#include <cstdint>

namespace AimingOverhaul::Ready {

// Once a frame, with whether the player sprints, the gun's weight in kilograms, and whether a gun of
// the player's own is in the hands; with none the gun is up at once.
void Update(float seconds, bool sprinting, float kilograms, bool gunInHands);

// Each input signal: fire or aim pressed brings the gun up, once any sprint is over.
void OnSignal(uint32_t signal);

// The gun up at once, with no raise asked for: a gun switched for another.
void Drop();

// Whether the sprint or its end holds the gun, refusing shots and sights.
bool Holding();

// How far the arms hold the gun low this frame.
Body::Offset Posed();

void SetEnabled(bool enabled);

}
