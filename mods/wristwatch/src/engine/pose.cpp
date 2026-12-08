// A skeleton's posing, which the plugin's bone writes follow.
#include "engine/pose.h"

#include "engine/entity.h"
#include "engine/memory.h"
#include "fcse_api.h"

namespace {
    using PoseFn = void(__fastcall*)(uint8_t* skeleton);
    using PoseJobFn = void(__cdecl*)(uint32_t** context);

    // A skeleton posed while marked dirty, and its posing as a job every frame, the job's first field its
    // declaration: four counts of buffers, then the buffers, the skeleton after the bones.
    FCSE::Relocation<PoseFn> g_poseSite{FCSE::Uplay(0x003322C0)};
    FCSE::Relocation<PoseJobFn> g_poseJobSite{FCSE::Uplay(0x0064EC50)};
    PoseFn g_pose = nullptr;
    PoseJobFn g_poseJob = nullptr;
    Wristwatch::Pose::PosedFn g_posed = nullptr;

    void __fastcall OnPose(uint8_t* skeleton) {
        const bool dirty = (Wristwatch::Field<uint32_t>(skeleton, Wristwatch::Entity::kSkeletonFlags) &
                            Wristwatch::Entity::kSkeletonDirty) != 0;
        g_pose(skeleton);
        if (dirty) {
            g_posed(skeleton);
        }
    }

    void __cdecl OnPoseJob(uint32_t** context) {
        g_poseJob(context);
        const uint32_t* job = *context;
        g_posed(reinterpret_cast<uint8_t*>(job[5 + job[0] + job[1] + job[2]]));
    }
}

namespace Wristwatch::Pose {

bool Install(PosedFn posed) {
    const FCSE_PluginAPI* api = FCSE::ApiPointer();
    if (!g_poseSite || !g_poseJobSite) {
        api->Log("pose: the skeleton posing was not found in this build");
        return false;
    }
    g_posed = posed;
    return api->Hook(reinterpret_cast<void*>(g_poseSite.address()), reinterpret_cast<void*>(&OnPose),
                     reinterpret_cast<void**>(&g_pose)) &&
           api->Hook(reinterpret_cast<void*>(g_poseJobSite.address()), reinterpret_cast<void*>(&OnPoseJob),
                     reinterpret_cast<void**>(&g_poseJob));
}

}
