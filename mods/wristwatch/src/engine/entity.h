// Entities, their components and posed skeletons, by offset.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

namespace Wristwatch::Entity {

// A skeleton's flags, and the value the stock watch sets in them when it turns its dial.
inline constexpr ptrdiff_t kSkeletonFlags = 0x30;
inline constexpr uint32_t kSkeletonTurned = 3;

// False, and logged, when this build lacks one of the calls below.
bool Install();

// The entity a handle holds, null for none.
uint8_t* OfHandle(const void* handle);
// An entity's component of a class, by the class name's hash, or null.
uint8_t* Component(uint8_t* entity, uint32_t classId);
// An entity's skeleton through its graphic component, or null; changed marks it changed, so the engine poses and
// places it again this frame.
uint8_t* Skeleton(uint8_t* entity, bool changed = false);
// How many models an entity's graphic component holds, and the path hash of one's file; false until it is loaded.
uint32_t ModelCount(uint8_t* entity);
bool ModelPath(uint8_t* entity, uint32_t index, uint32_t& hash);
// The index of the bone named, or -1.
int FindBone(uint8_t* skeleton, uint32_t name);
// How many bones a skeleton holds, and the name hash of one.
int BoneCount(uint8_t* skeleton);
uint32_t BoneName(uint8_t* skeleton, int bone);
// A bone's frame in its parent's, its frame in the model's, and its parent's index, -1 for none.
float* Local(uint8_t* skeleton, int bone);
float* Model(uint8_t* skeleton, int bone);
int Parent(uint8_t* skeleton, int bone);
// Marks a bone as set by hand, so posing leaves its frames alone, as the stock watch marks its hands and dial.
void Hold(uint8_t* skeleton, int bone);
// Hangs the entity a handle holds on a bone, by its name's hash, of another entity.
void Bind(uint8_t* parent, uint8_t* handle, uint32_t bone);
bool Bound(uint8_t* entity);
// CEntity::SetMatrix: an entity's frame on the bone it hangs on, 4x4 rows aligned to 16 bytes.
void SetFrame(uint8_t* entity, const float* frame);
void SetVisible(uint8_t* entity, bool visible);
// The proxies of the entities bound under an entity, empty for none.
std::span<uint8_t*> Children(uint8_t* entity);
// Sets how many of them the engine walks, the first `count`.
void SetChildCount(uint8_t* entity, uint32_t count);
// Whether an entity's name, the archetype's for one spawned from an archetype, is `name`.
bool Named(uint8_t* entity, const char* name);
// Makes the graphic component of one entity draw in the near depth range and cast shadows as another's does.
void MirrorRender(uint8_t* source, uint8_t* target);

}
