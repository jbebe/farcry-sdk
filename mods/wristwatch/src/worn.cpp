// The watch worn on the left forearm, whose hands show the game's clock.
#include "worn.h"

#include "engine/clock.h"
#include "engine/entity.h"
#include "engine/frames.h"
#include "engine/memory.h"
#include "engine/player.h"
#include "engine/pose.h"
#include "engine/spawn.h"
#include "fcse_api.h"
#include "raise.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <numbers>
#include <string>
#include <utility>

namespace {
    using Wristwatch::Field;
    namespace Entity = Wristwatch::Entity;

    constexpr const char* kArchetype = "Wristwatch.Worn";
    constexpr uint32_t kForearm = FCSE::Crc32("L D Forearm twist U");
    // The hands' and ring's bones, in the order the arrays below keep them.
    constexpr uint32_t kBones[3] = {FCSE::Crc32("ArrowHours"), FCSE::Crc32("ArrowMinutes"), FCSE::Crc32("Ring")};
    constexpr const char* kBoneNames[3] = {"ArrowHours", "ArrowMinutes", "Ring"};
    constexpr float kTurn = 2.0f * std::numbers::pi_v<float>;
    constexpr float kSecondsInHalfDay = 43200.0f;
    constexpr float kSecondsInHour = 3600.0f;
    // The strategy's dial angle, which the ring turns by while the dial is open, and its mode that opens it.
    constexpr ptrdiff_t kStrategyDialAngle = 0x6C;
    constexpr ptrdiff_t kStrategyControlMode = 0x80;
    // Seconds the entity may take to load, and how often a binding is tried, before one warning.
    constexpr float kLoadWait = 10.0f;
    constexpr int kBindTries = 10;
    // Seconds the skeleton may take to hold the hands and ring before one warning.
    constexpr float kBonesWait = 10.0f;

    // The watch's frame on the forearm bone, from model\mount.json: on the back of the wrist, sunk to the strap.
    alignas(16) constexpr float kMount[16] = {
        1.0f,      0.0f,       0.0f,       0.0f,
        0.0f,      -0.996782f, 0.080160f,  0.0f,
        0.0f,      -0.080160f, -0.996782f, 0.0f,
        0.058312f, 0.035394f,  -0.001598f, 1.0f,
    };

    // Metres along the dial's normal, negative toward the arm, by the path hash of the first-person arms' model.
    struct ArmSeat {
        uint32_t avatar;
        float offset;
    };
    constexpr ArmSeat kSeats[] = {
        {FCSE::Crc32("graphics\\actors\\buddy_andrehyppolite\\andrehyppolite_avatar.xbg"), 0.0f},
        {FCSE::Crc32("graphics\\actors\\buddy_frankbilders\\frankbilders_avatar.xbg"), 0.0f},
        {FCSE::Crc32("graphics\\actors\\buddy_hakimechebbi\\hakimechebbi_avatar.xbg"), 0.0f},
        {FCSE::Crc32("graphics\\actors\\buddy_josipidromeno\\josipidromeno_avatar.xbg"), -0.0048f},
        {FCSE::Crc32("graphics\\actors\\buddy_martyalencar\\martyalencar_avatar.xbg"), 0.0f},
        {FCSE::Crc32("graphics\\actors\\buddy_paulferenc\\paulferenc_avatar.xbg"), 0.0f},
        {FCSE::Crc32("graphics\\actors\\buddy_quarbani\\quarbani_avatar.xbg"), 0.0f},
        {FCSE::Crc32("graphics\\actors\\buddy_warrenclyde\\warrenclyde_avatar.xbg"), 0.0f},
        {FCSE::Crc32("graphics\\actors\\buddy_xianyongbai\\xianyongbai_avatar.xbg"), 0.0f},
        // Flora, Michele and Nasreen.
        {FCSE::Crc32("graphics\\characters\\buddies\\warren\\warren_avatar.xbg"), -0.0032f},
    };

    bool g_enabled = false;
    // On the game thread: the pawn the watch was made for, its handle and what is done with it.
    uint8_t* g_owner = nullptr;
    uint8_t* g_handle = nullptr;
    bool g_bound = false;
    bool g_warnedLoad = false;
    bool g_warnedBones = false;
    bool g_warnedBind = false;
    // The offset the watch's frame is seated by, and the model hash an unknown arm was warned for.
    float g_seat = 0.0f;
    bool g_seated = false;
    uint32_t g_warnedArm = 0;
    float g_loading = 0.0f;
    float g_looking = 0.0f;
    int g_tries = 0;

    // The posed skeleton, its bones' indices, parents and rest frames, published once all are set; and the angles
    // the bones are turned by, radians.
    std::atomic<uint8_t*> g_skeleton{nullptr};
    int g_bone[3] = {-1, -1, -1};
    int g_parent[3] = {-1, -1, -1};
    float g_rest[3][16] = {};
    std::atomic<float> g_angle[3] = {};

    // The bone's rest frame turned about its own up axis, as the stock watch turns its hands and dial; posed
    // after the engine, so the turn stays.
    void Turn(uint8_t* skeleton, int which, float angle) {
        const int bone = g_bone[which];
        if (bone < 0) {
            return;
        }
        const float c = std::cos(angle), s = std::sin(angle);
        const float turn[16] = {c, 0.0f, -s, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, s, 0.0f, c, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f};
        float* local = Entity::Local(skeleton, bone);
        Wristwatch::Frames::Then(turn, g_rest[which], local);
        float* model = Entity::Model(skeleton, bone);
        if (g_parent[which] >= 0) {
            Wristwatch::Frames::Then(local, Entity::Model(skeleton, g_parent[which]), model);
        } else {
            std::copy_n(local, 16, model);
        }
    }

    void Posed(uint8_t* skeleton) {
        if (skeleton == nullptr || skeleton != g_skeleton) {
            return;
        }
        for (int i = 0; i < 3; ++i) {
            Turn(skeleton, i, g_angle[i]);
        }
    }

    void Reset() {
        g_skeleton = nullptr;
        g_owner = nullptr;
        g_handle = nullptr;
        g_bound = false;
        g_warnedLoad = g_warnedBones = g_warnedBind = false;
        g_seat = 0.0f;
        g_seated = false;
        g_warnedArm = 0;
        g_loading = 0.0f;
        g_looking = 0.0f;
        g_tries = 0;
        std::fill_n(g_bone, 3, -1);
    }

    // True once all three bones are found; until then it looks again, and after kBonesWait seconds warns once.
    bool FindBones(uint8_t* skeleton, float seconds) {
        int missing = -1;
        for (int i = 0; i < 3; ++i) {
            g_bone[i] = Entity::FindBone(skeleton, kBones[i]);
            if (g_bone[i] < 0) {
                missing = i;
            }
        }
        if (missing >= 0) {
            if ((g_looking += seconds) > kBonesWait && !std::exchange(g_warnedBones, true)) {
                const int count = Entity::BoneCount(skeleton);
                std::string text;
                for (int i = 0; i < 3; ++i) {
                    text += g_bone[i] < 0 ? std::string(" ") + kBoneNames[i] : "";
                }
                for (int i = 0; i < std::min(count, 4); ++i) {
                    char hash[16];
                    std::snprintf(hash, sizeof(hash), " %08X", Entity::BoneName(skeleton, i));
                    text += i == 0 ? " | first hashes:" : "";
                    text += hash;
                }
                FCSE::Logf("worn: the skeleton lacks the bones%s | %d bones", text.c_str(), count);
            }
            return false;
        }
        for (int i = 0; i < 3; ++i) {
            g_parent[i] = Entity::Parent(skeleton, g_bone[i]);
            std::copy_n(Entity::Local(skeleton, g_bone[i]), 16, g_rest[i]);
        }
        return true;
    }

    // Sets the watch's frame, kMount moved along the dial's normal by the offset.
    void SetMount(uint8_t* entity, float offset) {
        alignas(16) float mount[16];
        std::copy_n(kMount, 16, mount);
        for (int i = 0; i < 3; ++i) {
            mount[12 + i] -= offset * kMount[4 + i];
        }
        Entity::SetFrame(entity, mount);
        g_seat = offset;
    }

    // True once the arm's model is read: its offset from kSeats, or 0 with one warning for a model not in it. In
    // first person the full body's slot is emptied, so an empty slot is passed over.
    bool ReadSeat(uint8_t* body, float& offset) {
        const uint32_t count = Entity::ModelCount(body);
        uint32_t first = 0;
        bool read = false;
        for (uint32_t i = 0; i < count; ++i) {
            uint32_t hash = 0;
            if (!Entity::ModelPath(body, i, hash)) {
                continue;
            }
            for (const ArmSeat& seat : kSeats) {
                if (seat.avatar == hash) {
                    offset = seat.offset;
                    return true;
                }
            }
            first = read ? first : hash;
            read = true;
        }
        if (!read) {
            return false;
        }
        offset = 0.0f;
        if (std::exchange(g_warnedArm, first) != first) {
            FCSE::Logf("worn: the player's arms are not a model the watch is seated for | %u models, first %08X", count,
                       first);
        }
        return true;
    }

    // Seats the watch on the arm the player wears, again if the arm has changed.
    void Seat(uint8_t* body, uint8_t* entity) {
        float offset = 0.0f;
        if (ReadSeat(body, offset) && (!g_seated || offset != g_seat)) {
            SetMount(entity, offset);
            g_seated = true;
        }
    }

    void Bind(uint8_t* pawn, uint8_t* entity) {
        uint8_t* body = Wristwatch::Player::PawnEntity(pawn);
        if (body == nullptr) {
            return;
        }
        Entity::Bind(body, g_handle, kForearm);
        SetMount(entity, 0.0f);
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
        if (!Wristwatch::Clock::Seconds(seconds)) {
            return;
        }
        g_angle[0] = std::fmod(seconds, kSecondsInHalfDay) / kSecondsInHalfDay * kTurn;
        g_angle[1] = std::fmod(seconds, kSecondsInHour) / kSecondsInHour * kTurn;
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
    g_enabled = Spawn::Install() && Clock::Install() && Pose::Install(&Posed);
    if (!g_enabled) {
        FCSE::ApiPointer()->Log("worn: off, the engine's spawning, clock or posing was not found");
    }
    return g_enabled;
}

void Forget() { Reset(); }

void Tick(float seconds) {
    if (!g_enabled) {
        return;
    }
    uint8_t* pawn = Player::Pawn();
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
    if (!g_bound && g_tries < kBindTries) {
        Bind(pawn, entity);
    }

    if (g_bound && Player::PawnEntity(pawn) != nullptr) {
        Seat(Player::PawnEntity(pawn), entity);
    }
    Entity::MirrorRender(Player::PawnEntity(pawn), entity);
    SetHands();
    uint8_t* strategy = Raise::Up() ? const_cast<uint8_t*>(Raise::Strategy()) : nullptr;
    const bool dial = strategy != nullptr && Field<int32_t>(strategy, kStrategyControlMode) == 1;
    g_angle[2] = dial ? Field<float>(strategy, kStrategyDialAngle) : 0.0f;
    for (int i = 0; i < 3; ++i) {
        Turn(g_skeleton, i, g_angle[i]);
        Entity::Hold(g_skeleton, g_bone[i]);
    }
    Field<uint32_t>(g_skeleton, Entity::kSkeletonFlags) |= Entity::kSkeletonTurned;
    Entity::Skeleton(entity, true);
}

}
