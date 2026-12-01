// The engine's entities, components and posed skeletons, as the plugin's parts reach them.
#pragma once

#include <cstddef>
#include <cstdint>

namespace MapOverhaul::Engine {

template <class T>
T& Field(const void* object, ptrdiff_t offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(const_cast<void*>(object)) + offset);
}

// A skeleton's bones, each its name's hash, its posed 4x4 (axis rows right, ahead, up, then its place) and its
// parent's index.
inline constexpr ptrdiff_t kBones = 0x20;
inline constexpr ptrdiff_t kBoneCount = 0x2C;
inline constexpr ptrdiff_t kBoneSize = 0xA0;
inline constexpr ptrdiff_t kBoneLocal = 0x10;
inline constexpr ptrdiff_t kBoneModel = 0x50;
// A skeleton's flags, the first set while it waits to be posed.
inline constexpr ptrdiff_t kSkeletonFlags = 0x30;
inline constexpr uint32_t kSkeletonDirty = 1;
inline constexpr ptrdiff_t kBoneParent = 0x90;

inline uint8_t* BoneAt(uint8_t* skeleton, uint32_t index) {
    return Field<uint8_t*>(skeleton, kBones) + index * kBoneSize;
}

inline uint32_t BoneCount(uint8_t* skeleton) {
    return Field<uint32_t>(skeleton, kBoneCount);
}

inline uint32_t BoneName(uint8_t* skeleton, uint32_t index) {
    return Field<uint32_t>(BoneAt(skeleton, index), 0);
}

inline int BoneParent(uint8_t* skeleton, uint32_t index) {
    return Field<int>(BoneAt(skeleton, index), kBoneParent);
}

inline float* Model(uint8_t* skeleton, uint32_t index) {
    return &Field<float>(BoneAt(skeleton, index), kBoneModel);
}

// A bone's frame in its parent's, which posing makes its model frame from.
inline float* Local(uint8_t* skeleton, uint32_t index) {
    return &Field<float>(BoneAt(skeleton, index), kBoneLocal);
}

// A skeleton's box round its bones' places, its least corner then its greatest, which posing it makes and the
// renderer culls it by: made again round where the bones are now.
void Enclose(uint8_t* skeleton);

// The index of the bone named, or -1.
int FindBone(uint8_t* skeleton, uint32_t name);
// A graphic component's skeleton, and a pawn's body's.
uint8_t* SkeletonOf(uint8_t* graphic);
uint8_t* BodySkeleton(uint8_t* pawn);
// The entity a handle holds, null for none.
uint8_t* EntityOf(const void* handle);
// CEntity::Lock, which finishes an entity's loading before it is used.
void Lock(uint8_t* entity);
// An entity's component of a class, by the class name's hash, or null.
uint8_t* ComponentOf(uint8_t* entity, uint32_t classId);
// Hangs the entity a handle holds on a bone, by its name's hash, of another entity, keeping its place in the
// world as its offset from the bone; an entity bound already stays where it is bound.
void Bind(uint8_t* parent, uint8_t* handle, uint32_t bone);
// The entity an entity is bound to, or null; and the entity let go of by it.
uint8_t* ParentOf(uint8_t* entity);
void Unbind(uint8_t* entity);
// CEntity::SetMatrix: an entity's frame, 4x4 rows aligned to 16 bytes, on the bone it hangs on, else in the world.
void SetFrame(uint8_t* entity, const float* frame);
// CEntity::SetIsVisible, and the flag it sets.
void SetVisible(uint8_t* entity, bool visible);
bool Visible(uint8_t* entity);
// Whether the engine's functions above were found.
bool Found();
// The world loaded now, as its descriptor names it ("world1"), or null where its functions were not found; and
// whether they were, without making the descriptor as asking for the name does.
const char* WorldName();
bool WorldNameFound();

}
