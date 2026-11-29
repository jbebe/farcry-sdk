#include "level.h"

#include "arm.h"
#include "compass.h"
#include "engine.h"
#include "fcse_api.h"
#include "fold.h"
#include "read.h"
#include "turns.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace MapOverhaul::Level {

namespace {
    using namespace Turns;
    using Engine::Field;
    using Engine::Model;
    using UpdateFn = void(__fastcall*)(void* strategy, void* unused, float seconds);
    using GetWielderFn = uint8_t*(__fastcall*)(void* equipment, void* unused);
    using CategoryFn = const uint32_t*(__fastcall*)(void* equipment, void* unused);
    using PoseFn = void(__fastcall*)(uint8_t* skeleton);
    using PoseJobFn = void(__cdecl*)(uint32_t** context);

    // CGadgetMapStrategy's Update, every frame for each map-like gadget, found past its first two
    // instructions, which Inventory Overhaul's hook overwrites; and CEquipmentBase::GetWielder.
    FCSE::Relocation<uint8_t*> g_updateBody{FCSE::Pattern(
        "53 55 56 57 51 D9 1C 24 8B D9 E8 ?? ?? ?? ?? 8B 83 70 01 00 00 8B 30")};
    constexpr ptrdiff_t kUpdateEntry = -7;
    FCSE::Relocation<GetWielderFn> g_getWielder{FCSE::Uplay(0x00156BA0)};
    // A skeleton posed while marked dirty, and its posing as a job every frame, the job's first field its
    // declaration: four counts of buffers, then the buffers, the skeleton after the bones.
    FCSE::Relocation<PoseFn> g_poseSite{FCSE::Uplay(0x003322C0)};
    FCSE::Relocation<PoseJobFn> g_poseJobSite{FCSE::Uplay(0x0064EC50)};
    UpdateFn g_update = nullptr;
    PoseFn g_pose = nullptr;
    PoseJobFn g_poseJob = nullptr;

    // The strategy's equipment and the equipment's category, the map's being "map"; and its byte set while the
    // monocular is up, which hides the map.
    constexpr ptrdiff_t kStrategyEquipment = 0x38;
    constexpr ptrdiff_t kMonocularEquipped = 0x2D9;
    constexpr size_t kCategorySlot = 0x8C / sizeof(void*);
    constexpr uint32_t kMap = FCSE::Crc32("map");
    constexpr uint32_t kCamera = FCSE::Crc32("Camera");

    // Seconds the hold takes to come on as the map comes out and to go as it is put away; and how far lower than
    // level it holds the folded map up to read, on the game's own map hold, which has it at the eye's height.
    constexpr float kEase = 0.25f;
    constexpr float kReadingLower = 0.61f;

    std::atomic<uint8_t*> g_skeleton{nullptr};
    int g_camera = -1;
    std::array<Arm::Bones, 2> g_arms;
    std::atomic<float> g_weight{0.0f};
    // How far the hold has come on its lowering for the folded map, 0 to 1.
    std::atomic<float> g_lowering{0.0f};
    // How far the look has turned while the sheet is read close, which the sheet is turned back by.
    std::atomic<float> g_yaw{0.0f};
    // What the last hold left in each hand: a hand still holding it was not posed again since.
    std::array<std::array<float, 16>, 2> g_written = {};

    bool FindBones(uint8_t* skeleton) {
        g_camera = Engine::FindBone(skeleton, kCamera);
        return g_camera >= 0 && Arm::Find(skeleton, 'L', g_arms[0]) && Arm::Find(skeleton, 'R', g_arms[1]);
    }

    void __fastcall OnUpdate(void* strategy, void* unused, float seconds) {
        g_update(strategy, unused, seconds);
        void* equipment = Field<void*>(strategy, kStrategyEquipment);
        if (equipment == nullptr || *Field<CategoryFn*>(equipment, 0)[kCategorySlot](equipment, nullptr) != kMap) {
            return;
        }
        uint8_t* pawn = g_getWielder(equipment, nullptr);
        uint8_t* skeleton = pawn != nullptr ? Engine::BodySkeleton(pawn) : nullptr;
        if (skeleton != nullptr && skeleton != g_skeleton) {
            g_skeleton = nullptr;
            if (!FindBones(skeleton)) {
                return;
            }
            g_skeleton = skeleton;
        }
        // The monocular is held to the eye, so the hold lets the arms go with the view while it is up; in a
        // vehicle the folded sheet is held over the knee, read by looking down at it.
        const bool monocular = Field<uint8_t>(strategy, kMonocularEquipped) != 0;
        const bool holding = skeleton != nullptr && !Fold::InVehicle();
        const float step = std::clamp(seconds / kEase, 0.0f, 1.0f);
        const float weight = g_weight;
        g_weight = holding && !monocular ? std::min(1.0f, weight + step) : std::max(0.0f, weight - step);
        const float lowering = g_lowering;
        g_lowering = holding && !monocular && Fold::Reading() ? std::min(1.0f, lowering + step)
                                                               : std::max(0.0f, lowering - step);
        g_yaw = Read::Update(holding ? pawn : nullptr, monocular, seconds);
        Fold::Update(static_cast<uint8_t*>(strategy), pawn, monocular, seconds);
    }

    // The hands taken about the eye, back by the view's pitch as far as the hold has come on and about the body's up
    // axis by how far the look has turned while the sheet is read close, the arms bent to reach them; the shoulders
    // and the rest of the body keep the game's pose.
    void Hold(uint8_t* skeleton) {
        const float weight = g_weight;
        if (skeleton != g_skeleton || weight <= 0.0f) {
            return;
        }
        const float* eye = Model(skeleton, g_camera);
        const float pitch = std::asin(std::clamp(eye[6], -1.0f, 1.0f));
        const float angle = -pitch * weight - kReadingLower * g_lowering;
        const float yaw = -g_yaw.load();
        const V3 right = {eye[0], eye[1], eye[2]};
        if (Length(right) < 1e-6f || (std::fabs(angle) < 1e-5f && std::fabs(yaw) < 1e-5f)) {
            return;
        }
        const M3 turn = Times(About({0.0f, 0.0f, 1.0f}, yaw), About(Unit(right), angle));
        const V3 pivot = PlaceOf(eye);
        for (size_t side = 0; side < g_arms.size(); ++side) {
            const Arm::Bones& arm = g_arms[side];
            const float* hand = Model(skeleton, arm.hand);
            if (std::equal(hand, hand + 16, g_written[side].begin())) {
                continue;
            }
            float goal[16];
            std::copy_n(hand, 16, goal);
            TurnFrame(goal, turn, pivot);
            Arm::Reach(skeleton, arm, goal, 1.0f);
            std::copy_n(hand, 16, g_written[side].begin());
        }
    }

    void __fastcall OnPose(uint8_t* skeleton) {
        const bool dirty = (Field<uint32_t>(skeleton, Engine::kSkeletonFlags) & Engine::kSkeletonDirty) != 0;
        g_pose(skeleton);
        if (dirty) {
            Hold(skeleton);
            Fold::Pose(skeleton);
            Compass::Pose(skeleton);
        }
    }

    void __cdecl OnPoseJob(uint32_t** context) {
        g_poseJob(context);
        const uint32_t* job = *context;
        uint8_t* skeleton = reinterpret_cast<uint8_t*>(job[5 + job[0] + job[1] + job[2]]);
        Hold(skeleton);
        Fold::Pose(skeleton);
        Compass::Pose(skeleton);
    }

    template <class Fn>
    bool Hook(uintptr_t site, Fn detour, Fn* original) {
        return site != 0 && FCSE::ApiPointer()->Hook(reinterpret_cast<void*>(site), reinterpret_cast<void*>(detour),
                                                     reinterpret_cast<void**>(original));
    }
}

bool Install() {
    const bool hooked = g_updateBody && g_getWielder &&
                        Hook(reinterpret_cast<uintptr_t>(g_updateBody.get() + kUpdateEntry), &OnUpdate, &g_update) &&
                        Hook(g_poseSite.address(), &OnPose, &g_pose) && Hook(g_poseJobSite.address(), &OnPoseJob, &g_poseJob);
    FCSE::Logf("level: %s", hooked ? "the sheet stays level as the view looks up and down"
                                    : "off, the map's update or the posing was not found");
    return hooked;
}

}
