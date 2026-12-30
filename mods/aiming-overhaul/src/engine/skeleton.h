// A body's skeleton as the engine poses it: its bones, and each time they are posed anew.
#pragma once

#include <cstdint>

namespace AimingOverhaul::Skeleton {

// One posed bone: its 4x4 in the body's own axes, x right, y ahead, z up, whose first three rows
// are the bone's axes and the fourth its place; and its parent's index, below nought for none.
struct Bone {
    float* model;
    int parent;
};

// The skeleton the pawn's first-person body is posed on, which the camera turns with; or null.
// `repose` has its bones posed again this frame though the animation has not moved them.
uint8_t* Of(uint8_t* pawn, bool repose);

// The skeleton of a CGraphicComponent, such as a gun's, or null; `repose` as for `Of`.
uint8_t* OfGraphic(uint8_t* graphic, bool repose = false);

uint32_t Count(uint8_t* skeleton);
Bone At(uint8_t* skeleton, uint32_t index);

// The index of the bone whose name has this CRC-32, or -1.
int Find(uint8_t* skeleton, uint32_t name);

// The index of the bone at the origin of a gun's model as its clips pose it: the root, or the bone
// resting on it where the clips miss the root.
int GunRoot(uint8_t* skeleton);

// Runs after the engine poses a skeleton's bones anew from their animated ones, on whichever thread
// posed them.
using PosedFn = void (*)(uint8_t* skeleton);

// Runs as an entity bound to one of a skeleton's bones, such as a weapon in hand, is placed from
// it: the entity's binding, and a copy of that bone's posed matrix to place it from. True places the
// entity from the copy as changed.
using AttachedFn = bool (*)(uint8_t* skeleton, int bone, uint8_t* child, float* model);

// Runs once an entity bound to a bone is placed, `attached` having had its say: the entity's binding
// and the matrix it is placed with.
using PlacedFn = void (*)(const uint8_t* child, const float* placed);

// False, and logged, when posing cannot be hooked.
bool Install(PosedFn posed, AttachedFn attached, PlacedFn placed);

}
