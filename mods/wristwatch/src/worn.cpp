// The watch worn on the left forearm, whose hands show the game's clock.
#include "worn.h"

#include "engine/clock.h"
#include "engine/entity.h"
#include "engine/frames.h"
#include "engine/memory.h"
#include "engine/player.h"
#include "engine/save.h"
#include "engine/spawn.h"
#include "fcse_api.h"
#include "fit.h"
#include "raise.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <utility>

namespace {
    namespace Clock = Wristwatch::Clock;
    namespace Entity = Wristwatch::Entity;
    namespace Fit = Wristwatch::Fit;

    constexpr const char* kArchetype = "Wristwatch.Worn";
    constexpr uint32_t kForearm = FCSE::Crc32("L D Forearm twist U");
    constexpr float kSecondsInHalfDay = 43200.0f;
    constexpr float kSecondsInHour = 3600.0f;
    // Seconds the entity may take to load, and how often a binding is tried, before one warning.
    constexpr float kLoadWait = 10.0f;
    constexpr int kBindTries = 10;
    // Seconds the skeleton may take to hold the hands and ring before one warning.
    constexpr float kBonesWait = 10.0f;

    // A bone the watch moves: its name, where the skeleton keeps it, its parent, its rest frame, the angle it is
    // turned by, radians, and the metres it is shifted along -y of its parent's frame.
    struct Bone {
        uint32_t hash;
        const char* name;
        int index = -1;
        int parent = -1;
        float rest[16] = {};
        float angle = 0.0f;
        float shift = 0.0f;
    };
    enum { kHour, kMinute, kRing, kStrap, kBoneCount };

    bool g_enabled = false;
    // The pawn the watch was made for, its handle and what is done with it.
    uint8_t* g_owner = nullptr;
    uint8_t* g_handle = nullptr;
    bool g_bound = false;
    bool g_warnedLoad = false;
    bool g_warnedBones = false;
    bool g_warnedBind = false;
    // Whether the watch is seated for this pawn's arms, and the model hash an unknown arm was warned for.
    bool g_seated = false;
    uint32_t g_warnedArm = 0;
    float g_loading = 0.0f;
    float g_looking = 0.0f;
    int g_tries = 0;

    // The watch's skeleton, set once all its bones are found.
    uint8_t* g_skeleton = nullptr;
    Bone g_bones[kBoneCount] = {
        {FCSE::Crc32("ArrowHours"), "ArrowHours"},
        {FCSE::Crc32("ArrowMinutes"), "ArrowMinutes"},
        {FCSE::Crc32("Ring"), "Ring"},
        {FCSE::Crc32("Strap"), "Strap"},
    };

    // Sets the bone's frames to its rest frame turned about its own up axis, as the stock watch turns its hands
    // and dial, then shifted by its shift.
    void Turn(uint8_t* skeleton, const Bone& bone) {
        const float c = std::cos(bone.angle), s = std::sin(bone.angle);
        const float turn[16] = {c, 0.0f, -s, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, s, 0.0f, c, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f};
        float* local = Entity::Local(skeleton, bone.index);
        Wristwatch::Frames::Then(turn, bone.rest, local);
        local[13] -= bone.shift;
        float* model = Entity::Model(skeleton, bone.index);
        if (bone.parent >= 0) {
            Wristwatch::Frames::Then(local, Entity::Model(skeleton, bone.parent), model);
        } else {
            std::copy_n(local, 16, model);
        }
    }

    // Forgets the skeleton, its bones, the binding and the bone search.
    void ResetSkeleton() {
        g_skeleton = nullptr;
        for (Bone& bone : g_bones) {
            bone.index = bone.parent = -1;
        }
        g_bound = false;
        g_tries = 0;
        g_looking = 0.0f;
        g_warnedBones = false;
    }

    void Reset() {
        ResetSkeleton();
        g_owner = nullptr;
        g_handle = nullptr;
        g_warnedLoad = g_warnedBind = false;
        g_seated = false;
        g_warnedArm = 0;
        g_loading = 0.0f;
    }

    // True once all the bones are found; until then it looks again, and after kBonesWait seconds warns once.
    bool FindBones(uint8_t* skeleton, float seconds) {
        std::string missing;
        for (Bone& bone : g_bones) {
            bone.index = Entity::FindBone(skeleton, bone.hash);
            missing += bone.index < 0 ? std::string(" ") + bone.name : "";
        }
        if (!missing.empty()) {
            if ((g_looking += seconds) > kBonesWait && !std::exchange(g_warnedBones, true)) {
                FCSE::Logf("worn: the skeleton lacks the bones%s | %d bones", missing.c_str(),
                           Entity::BoneCount(skeleton));
            }
            return false;
        }
        for (Bone& bone : g_bones) {
            bone.parent = Entity::Parent(skeleton, bone.index);
            std::copy_n(Entity::Local(skeleton, bone.index), 16, bone.rest);
        }
        return true;
    }

    // Sets the watch's frame, Fit::kMount moved along the dial's normal by the offset.
    void SetMount(uint8_t* entity, float offset) {
        alignas(16) float mount[16];
        std::copy_n(Fit::kMount, 16, mount);
        for (int i = 0; i < 3; ++i) {
            mount[12 + i] -= offset * Fit::kMount[4 + i];
        }
        Entity::SetFrame(entity, mount);
    }

    // True once the arm's model is read: its offset and strap shift from Fit::kSeats, or 0 with one warning for a
    // model not in it.
    // Empty model slots are passed over.
    bool ReadSeat(uint8_t* body, float& offset, float& strap) {
        const uint32_t count = Entity::ModelCount(body);
        uint32_t first = 0;
        bool read = false;
        for (uint32_t i = 0; i < count; ++i) {
            uint32_t hash = 0;
            if (!Entity::ModelPath(body, i, hash)) {
                continue;
            }
            for (const Fit::Seat& seat : Fit::kSeats) {
                if (seat.avatar == hash) {
                    offset = seat.offset;
                    strap = seat.strap;
                    return true;
                }
            }
            first = read ? first : hash;
            read = true;
        }
        if (!read) {
            return false;
        }
        offset = strap = 0.0f;
        if (std::exchange(g_warnedArm, first) != first) {
            FCSE::Logf("worn: the player's arms are not a model the watch is seated for | %u models, first %08X", count,
                       first);
        }
        return true;
    }

    // Sets the watch's frame, seated for the player's arms once their model is read.
    void Seat(uint8_t* body, uint8_t* entity) {
        if (g_seated) {
            return;
        }
        float offset = 0.0f;
        g_seated = ReadSeat(body, offset, g_bones[kStrap].shift);
        SetMount(entity, offset);
    }

    void Bind(uint8_t* body, uint8_t* entity) {
        if (body == nullptr) {
            return;
        }
        Entity::Bind(body, g_handle, kForearm);
        Seat(body, entity);
        Entity::SetVisible(entity, true);
        g_bound = Entity::Bound(entity);
        if (!g_bound && ++g_tries == kBindTries && !std::exchange(g_warnedBind, true)) {
            FCSE::ApiPointer()->Log("worn: the watch could not be bound to the forearm");
        }
    }

    // The hands' angles from the game's clock: the hour hand once round in twelve hours, the minute hand
    // smoothly once an hour.
    void SetHands() {
        float seconds = 0.0f;
        if (!Clock::Seconds(seconds)) {
            return;
        }
        g_bones[kHour].angle = std::fmod(seconds, kSecondsInHalfDay) / kSecondsInHalfDay * Clock::kTurn;
        g_bones[kMinute].angle = std::fmod(seconds, kSecondsInHour) / kSecondsInHour * Clock::kTurn;
    }

    // Removes the watch of a pawn that has gone, in a world that lives on.
    void Replace(uint8_t* pawn) {
        uint8_t* old = Entity::OfHandle(g_handle);
        const bool remove = g_owner != nullptr && pawn != nullptr && old != nullptr;
        if (remove) {
            Wristwatch::Spawn::Remove(old);
        }
        Reset();
        g_owner = pawn;
    }
}

namespace Wristwatch::Worn {

bool Install() {
    g_enabled = Spawn::Install() && Clock::Install();
    if (!g_enabled) {
        FCSE::ApiPointer()->Log("worn: off, the engine's spawning or clock was not found");
    }
    Save::Install(kArchetype);
    return g_enabled;
}

void Forget() { Reset(); }

void Tick(float seconds, uint8_t* pawn) {
    if (!g_enabled) {
        return;
    }
    if (pawn != g_owner) {
        Replace(pawn);
    }
    if (pawn == nullptr) {
        return;
    }
    if (g_handle == nullptr) {
        g_handle = Spawn::Archetype(kArchetype);
        if (g_handle == nullptr) {
            g_enabled = false;
            FCSE::ApiPointer()->Log("worn: the engine would not spawn the watch");
        }
        return;
    }
    uint8_t* entity = Entity::OfHandle(g_handle);
    if (g_skeleton != nullptr) {
        if (entity == nullptr) {
            Reset();
            return;
        }
        if (Entity::Skeleton(entity) != g_skeleton) {
            ResetSkeleton();
            return;
        }
    }
    if (entity == nullptr) {
        if ((g_loading += seconds) > kLoadWait && !std::exchange(g_warnedLoad, true)) {
            FCSE::ApiPointer()->Log("worn: the watch has not loaded");
        }
        return;
    }
    if (g_skeleton == nullptr) {
        uint8_t* skeleton = Entity::Skeleton(entity);
        if (skeleton != nullptr && FindBones(skeleton, seconds)) {
            g_skeleton = skeleton;
        }
        return;
    }
    uint8_t* body = Player::PawnEntity(pawn);
    if (!g_bound && g_tries < kBindTries) {
        Bind(body, entity);
    }
    if (g_bound && body != nullptr) {
        Seat(body, entity);
    }
    Entity::MirrorRender(body, entity);
    SetHands();
    g_bones[kRing].angle = Raise::DialOpen() ? Raise::DialAngle() : 0.0f;
    for (const Bone& bone : g_bones) {
        Turn(g_skeleton, bone);
        Entity::Hold(g_skeleton, bone.index);
    }
    Field<uint32_t>(g_skeleton, Entity::kSkeletonFlags) |= Entity::kSkeletonTurned;
    Entity::Skeleton(entity, true);
}

}
