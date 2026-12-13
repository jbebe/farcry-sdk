// Skeletons: the bones of a model and the rebuild of their matrices.
#pragma once

#include <cstddef>
#include <cstdint>

#include "dunia/memory.h"
#include "fcse_api.h"

namespace Dunia::CSkeletonObject {

// The pointer to the bones and how many there are, an int32.
inline constexpr ptrdiff_t kBones = 0x20;
inline constexpr ptrdiff_t kBoneCount = 0x2C;

// Flags; bit 0 is set while the bones' model matrices need rebuilding.
inline constexpr ptrdiff_t kFlags = 0x30;
inline constexpr uint32_t kDirty = 1;

// The bytes a bone takes, and in one: its name as a string ID, its matrix in its parent's space and
// its matrix in the model's.
inline constexpr size_t kBoneSize = 0xA0;
inline constexpr ptrdiff_t kBoneName = 0x00;
inline constexpr ptrdiff_t kBoneLocal = 0x10;
inline constexpr ptrdiff_t kBoneModel = 0x50;

// Where the model matrix's place is, from the bone.
inline constexpr ptrdiff_t kBoneModelPlace = kBoneModel + 0x30;

// The bone's parent as an int32 index, -1 for a root.
inline constexpr ptrdiff_t kBoneParent = 0x90;

// A byte; while it is nonzero the bone's model matrix is set directly and the rebuild leaves it.
inline constexpr ptrdiff_t kBoneModelFixed = 0x94;

// The bone at `index` of `skeleton`.
inline uint8_t* Bone(const void* skeleton, uint32_t index) {
    return Field<uint8_t*>(skeleton, kBones) + static_cast<size_t>(index) * kBoneSize;
}

inline int32_t BoneCount(const void* skeleton) {
    return Field<int32_t>(skeleton, kBoneCount);
}

// Rebuilds each bone's model matrix from its local one and its parent's while the skeleton is
// dirty.
using UpdateFn = void(__fastcall*)(void* skeleton, void* unused);
inline FCSE::Relocation<UpdateFn> Update{FCSE::Uplay(0x003322C0)};

// The same rebuild over the buffers of a job; `context` is the job's.
using UpdateJobFn = void(__cdecl*)(void* context);
inline FCSE::Relocation<UpdateJobFn> UpdateJob{FCSE::Uplay(0x0064EC50)};

}
