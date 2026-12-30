// A body's skeleton as the engine poses it: its bones, and each time they are posed anew.
//
// See docs/docs/engine-internals/first-person-aiming.md#leaning.
#include "engine/skeleton.h"

#include "engine/memory.h"
#include "engine/pawn.h"
#include "fcse_api.h"

#include <algorithm>
#include <cstddef>

namespace {
    using AimingOverhaul::Field;

    // The skeleton's bone matrices rebuilt, each bone's from its animated one and its parent's,
    // while the skeleton is marked dirty. __fastcall on the skeleton.
    using PoseFn = void(__fastcall*)(uint8_t* skeleton);
    FCSE::Relocation<PoseFn> g_pose{FCSE::Uplay(0x003322C0)};
    PoseFn g_originalPose = nullptr;

    // The same, as the skeleton's job, every frame the skeleton is wanted. __cdecl on the job's
    // context, whose first field is its declaration: four counts of buffers, then the buffers.
    using PoseJobFn = void(__cdecl*)(uint32_t** context);
    FCSE::Relocation<PoseJobFn> g_poseJob{FCSE::Uplay(0x0064EC50)};
    PoseJobFn g_originalPoseJob = nullptr;

    // An entity bound to a bone placed: the parent entity's matrix times the bone's posed one,
    // copied into the child binding. __thiscall on the parent's binding, with the child's and the
    // parent entity's matrix, its place left out where the parent binding says so.
    using PlaceChildFn = void(__fastcall*)(uint8_t* parent, void* unused, uint8_t* child,
                                           const float* matrix);
    FCSE::Relocation<PlaceChildFn> g_placeChild{FCSE::Uplay(0x005530F0)};
    PlaceChildFn g_originalPlaceChild = nullptr;

    // A parent binding's skeleton, once looked up; a child's bone index, -1 for none, and its matrix
    // from that bone.
    constexpr ptrdiff_t kParentSkeleton = 0xC0;
    constexpr ptrdiff_t kChildBone = 0x1C;
    constexpr ptrdiff_t kChildBoneMatrix = 0x40;

    // CGraphicComponent's skeleton through its vtable: to read, and to change, which marks its
    // bones to be posed again. __thiscall.
    using GraphicSkeletonFn = uint8_t*(__fastcall*)(uint8_t* graphic);
    constexpr ptrdiff_t kGraphicSkeletonSlot = 0x78 / 4;
    constexpr ptrdiff_t kGraphicChangeSkeletonSlot = 0x7C / 4;

    // In CPawn's data, the body's graphic component.
    constexpr ptrdiff_t kBodyGraphic = 0x0C;

    // The skeleton: its bones, how many, and its flags, bit 0 the bones awaiting a rebuild.
    constexpr ptrdiff_t kBones = 0x20;
    constexpr ptrdiff_t kBoneCount = 0x2C;
    constexpr ptrdiff_t kFlags = 0x30;
    // A bone: its name's CRC-32, posed matrix and parent index.
    constexpr ptrdiff_t kBoneSize = 0xA0;
    constexpr ptrdiff_t kBoneName = 0x00;
    constexpr ptrdiff_t kBoneModel = 0x50;
    constexpr ptrdiff_t kBoneParent = 0x90;

    // A bone most guns have lying on the root, with no offset from it.
    constexpr uint32_t kOnGunRoot = FCSE::Crc32("Weapon_Break");

    AimingOverhaul::Skeleton::PosedFn g_posed = nullptr;
    AimingOverhaul::Skeleton::AttachedFn g_attached = nullptr;
    AimingOverhaul::Skeleton::PlacedFn g_placed = nullptr;

    uint8_t* BoneAt(uint8_t* skeleton, uint32_t index) {
        return Field<uint8_t*>(skeleton, kBones) + index * kBoneSize;
    }

    void __fastcall PoseDetour(uint8_t* skeleton) {
        const bool dirty = (Field<uint32_t>(skeleton, kFlags) & 1) != 0;
        g_originalPose(skeleton);
        if (dirty) {
            g_posed(skeleton);
        }
    }

    // The job declares the bones, then the skeleton they belong to.
    void __cdecl PoseJobDetour(uint32_t** context) {
        g_originalPoseJob(context);
        const uint32_t* job = *context;
        g_posed(reinterpret_cast<uint8_t*>(job[5 + job[0] + job[1] + job[2]]));
    }

    // Takes `m`, the rigid `e` times a matrix, back to that matrix, and from it again. Each is
    // three axes of four floats, then a place.
    void Unturn(const float* e, float* m) {
        for (int j = 0; j < 16; j += 4) {
            float v[3] = {m[j], m[j + 1], m[j + 2]};
            if (j == 12) {
                for (int k = 0; k < 3; ++k) {
                    v[k] -= e[12 + k];
                }
            }
            for (int k = 0; k < 3; ++k) {
                m[j + k] = v[0] * e[4 * k] + v[1] * e[4 * k + 1] + v[2] * e[4 * k + 2];
            }
        }
    }

    void Turn(const float* e, float* m) {
        for (int j = 0; j < 16; j += 4) {
            const float v[3] = {m[j], m[j + 1], m[j + 2]};
            for (int k = 0; k < 3; ++k) {
                m[j + k] = v[0] * e[k] + v[1] * e[4 + k] + v[2] * e[8 + k] +
                           (j == 12 ? e[12 + k] : 0.0f);
            }
        }
    }

    void __fastcall PlaceChildDetour(uint8_t* parent, void* unused, uint8_t* child,
                                     const float* matrix) {
        g_originalPlaceChild(parent, unused, child, matrix);
        const int bone = Field<int>(child, kChildBone);
        uint8_t* skeleton = Field<uint8_t*>(parent, kParentSkeleton);
        float* placed = &Field<float>(child, kChildBoneMatrix);
        if (bone >= 0 && skeleton != nullptr) {
            float posed[16];
            std::copy_n(placed, 16, posed);
            Unturn(matrix, posed);
            if (g_attached(skeleton, bone, child, posed)) {
                Turn(matrix, posed);
                std::copy_n(posed, 16, placed);
            }
        }
        g_placed(child, placed);
    }
}

uint8_t* AimingOverhaul::Skeleton::OfGraphic(uint8_t* graphic, bool repose) {
    if (graphic == nullptr) {
        return nullptr;
    }
    const ptrdiff_t slot = repose ? kGraphicChangeSkeletonSlot : kGraphicSkeletonSlot;
    return Field<GraphicSkeletonFn*>(graphic, 0)[slot](graphic);
}

uint8_t* AimingOverhaul::Skeleton::Of(uint8_t* pawn, bool repose) {
    return OfGraphic(Field<uint8_t*>(Pawn::Data(pawn), kBodyGraphic), repose);
}

uint32_t AimingOverhaul::Skeleton::Count(uint8_t* skeleton) {
    // A skeleton torn down or still being built has no bones to read.
    return Field<uint8_t*>(skeleton, kBones) != nullptr ? Field<uint32_t>(skeleton, kBoneCount) : 0;
}

AimingOverhaul::Skeleton::Bone AimingOverhaul::Skeleton::At(uint8_t* skeleton, uint32_t index) {
    uint8_t* bone = BoneAt(skeleton, index);
    return {&Field<float>(bone, kBoneModel), Field<int>(bone, kBoneParent)};
}

int AimingOverhaul::Skeleton::Find(uint8_t* skeleton, uint32_t name) {
    const uint32_t count = Count(skeleton);
    for (uint32_t i = 0; i < count; ++i) {
        if (Field<uint32_t>(BoneAt(skeleton, i), kBoneName) == name) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

int AimingOverhaul::Skeleton::GunRoot(uint8_t* skeleton) {
    // A clip poses its bones by name, and the gold AK-47's root is named AK47_Gold where its clips, the
    // AK-47's, pose AK47: its root stays at the origin, unposed, with every other bone posed.
    if (Count(skeleton) > 0) {
        const float* place = At(skeleton, 0).model + 12;
        if (place[0] == 0.0f && place[1] == 0.0f && place[2] == 0.0f) {
            return (std::max)(Find(skeleton, kOnGunRoot), 0);
        }
    }
    return 0;
}

bool AimingOverhaul::Skeleton::Install(PosedFn posed, AttachedFn attached, PlacedFn placed) {
    g_posed = posed;
    g_attached = attached;
    g_placed = placed;
    if (!Hook(g_pose.address(), &PoseDetour, &g_originalPose) ||
        !Hook(g_poseJob.address(), &PoseJobDetour, &g_originalPoseJob) ||
        !Hook(g_placeChild.address(), &PlaceChildDetour, &g_originalPlaceChild)) {
        FCSE::ApiPointer()->Log(
            "skeleton: posing cannot be hooked, so the body neither leans nor moves with the gun, and "
            "a gun at a wall or after a sprint is held from firing without being seen to go down");
        return false;
    }
    return true;
}
