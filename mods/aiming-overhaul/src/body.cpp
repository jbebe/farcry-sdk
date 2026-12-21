// The player's first-person body as posed each frame. See body.h.
#include "body.h"

#include "engine/aim.h"
#include "engine/pawn.h"
#include "engine/skeleton.h"
#include "eyepiece.h"
#include "fcse_api.h"
#include "inertia.h"
#include "inspect.h"
#include "lean.h"
#include "math3.h"
#include "place.h"
#include "ready.h"
#include "recoil.h"
#include "shot_shake.h"
#include "scope_inertia.h"
#include "stance_dip.h"
#include "sight_turn.h"
#include "wall.h"

#include <windows.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <initializer_list>
#include <utility>

namespace {
    using AimingOverhaul::Body::Offset;
    using AimingOverhaul::Lean::Bend;
    namespace Skeleton = AimingOverhaul::Skeleton;

    // The bone the body bends at, everything above it bending with it; the one the view follows; and
    // where each arm starts, everything below it moving with the gun.
    constexpr uint32_t kSpine = FCSE::Crc32("Spine");
    constexpr uint32_t kCamera = FCSE::Crc32("Camera");
    constexpr uint32_t kLeftArm = FCSE::Crc32("L Clavicle");
    constexpr uint32_t kRightArm = FCSE::Crc32("R Clavicle");
    // Each arm's joints, which the arm bends at to reach the gun with the shoulder kept, left then
    // right; the elbow's helper blends the bones above and below it.
    constexpr uint32_t kUpperArms[2] = {FCSE::Crc32("L UpperArm"), FCSE::Crc32("R UpperArm")};
    constexpr uint32_t kForearms[2] = {FCSE::Crc32("L Forearm"), FCSE::Crc32("R Forearm")};
    constexpr uint32_t kHands[2] = {FCSE::Crc32("L Hand"), FCSE::Crc32("R Hand")};
    constexpr uint32_t kElbows[2] = {FCSE::Crc32("L Elbow"), FCSE::Crc32("R Elbow")};
    // The share of its whole reach past which an arm stretches no further: the shoulder comes along.
    constexpr float kMostStretch = 0.98f;

    // Where the arms turn as they move the gun, in the view's axes, metres right, ahead and
    // up: between the shoulders, below and behind the eye.
    constexpr float kPivot[3] = {0.0f, -0.1f, -0.15f};
    // The gun's middle in the same axes, under and ahead of the eye.
    constexpr float kGunMiddle[3] = {0.0f, 0.3f, -0.08f};

    // Milliseconds without a frame past which the player is not on foot, and nothing is posed.
    constexpr ULONGLONG kStaleMilliseconds = 200;

    // The skeleton followed, its spine and view bones, which bones the lean bends and which the
    // arms move; and the binding of the camera itself, of all that hangs from the view's bone.
    constexpr size_t kMostBones = 256;
    std::atomic<uint8_t*> g_skeleton{nullptr};
    int g_spine = -1;
    int g_camera = -1;
    std::array<bool, kMostBones> g_bends = {};
    std::array<bool, kMostBones> g_arms = {};
    // An arm's joints by index, and what moves each bone below a clavicle as the arm bends: the
    // shoulder's own stay, then the upper arm's, the forearm's and the hand's.
    struct Arm {
        int upper = -1;
        int forearm = -1;
        int hand = -1;
        int elbow = -1;
    };
    enum class Part : uint8_t { Shoulder, Upper, Forearm, Hand };
    std::array<Arm, 2> g_armJoints = {};
    std::array<int8_t, kMostBones> g_armOf = {};
    std::array<Part, kMostBones> g_partOf = {};
    std::atomic<uint8_t*> g_cameraBinding{nullptr};
    // What the last pose left in each bone, and what the animation itself last put there. The
    // animation writes most of the player's bones anew each frame but skips some now and then: one it
    // skipped still holds the last pose, and is given the animation's own back to be posed again.
    std::array<std::array<float, 16>, kMostBones> g_written = {};
    std::array<std::array<float, 16>, kMostBones> g_animated = {};

    // The body's pose this frame, two copies so a posing thread never reads one half written, and
    // when it was last followed.
    // `reach`: the arms bend to follow the gun, their shoulders kept, rather than move whole.
    struct Pose {
        Bend bend;
        Offset arms;
        bool reach = false;

        bool operator==(const Pose&) const = default;
    };
    Pose g_poses[2] = {};
    std::atomic<int> g_current{0};
    std::atomic<ULONGLONG> g_followed{0};

    // The right hand as the animation last held it, in the view's axes; the gun's middle until it is seen.
    std::atomic<float> g_hand[3] = {kGunMiddle[0], kGunMiddle[1], kGunMiddle[2]};

    bool StillWritten(uint32_t i, const float* model) {
        return std::equal(model, model + 16, g_written[i].begin());
    }

    // Takes the right hand's place in the view's axes from a bone the animation has just posed; one
    // still holding this mod's pose is left, so the pose never feeds back into the place.
    void MeasureHand(uint8_t* skeleton) {
        const int hand = g_armJoints[1].hand;
        if (hand < 0) {
            return;
        }
        const float* model = Skeleton::At(skeleton, hand).model;
        if (StillWritten(hand, model)) {
            return;
        }
        const float* camera = Skeleton::At(skeleton, g_camera).model;
        for (int j = 0; j < 3; ++j) {
            float along = 0.0f;
            for (int k = 0; k < 3; ++k) {
                along += (model[12 + k] - camera[12 + k]) * camera[4 * j + k];
            }
            g_hand[j] = along;
        }
    }

    // Marks the bones `tops` and every one below them in the tree as `set`'s, and no others; bones
    // come after their parents.
    void MarkBelow(uint8_t* skeleton, std::initializer_list<int> tops,
                   std::array<bool, kMostBones>& set) {
        const uint32_t count = Skeleton::Count(skeleton);
        set.fill(false);
        for (uint32_t i = 0; i < count; ++i) {
            const int parent = Skeleton::At(skeleton, i).parent;
            set[i] = std::find(tops.begin(), tops.end(), static_cast<int>(i)) != tops.end() ||
                     (parent >= 0 && static_cast<uint32_t>(parent) < i && set[parent]);
        }
    }

    // Sorts the bones below each clavicle by the nearest of the arm's joints at or above them.
    void FindArms(uint8_t* skeleton) {
        const uint32_t count = Skeleton::Count(skeleton);
        g_armOf.fill(-1);
        for (int side = 0; side < 2; ++side) {
            Arm& arm = g_armJoints[side];
            arm = {Skeleton::Find(skeleton, kUpperArms[side]), Skeleton::Find(skeleton, kForearms[side]),
                   Skeleton::Find(skeleton, kHands[side]), Skeleton::Find(skeleton, kElbows[side])};
            const int clavicle = Skeleton::Find(skeleton, side == 0 ? kLeftArm : kRightArm);
            if (clavicle < 0 || arm.upper < 0 || arm.forearm < 0 || arm.hand < 0) {
                continue;
            }
            const std::pair<int, Part> joints[] = {
                {arm.hand, Part::Hand}, {arm.forearm, Part::Forearm}, {arm.upper, Part::Upper},
                {clavicle, Part::Shoulder}};
            for (uint32_t i = 0; i < count; ++i) {
                for (int b = static_cast<int>(i); b >= 0 && g_armOf[i] < 0; b = Skeleton::At(skeleton, b).parent) {
                    for (const auto& [joint, part] : joints) {
                        if (b == joint) {
                            g_armOf[i] = static_cast<int8_t>(side);
                            g_partOf[i] = part;
                            break;
                        }
                    }
                }
            }
        }
    }

    // The bones the lean bends, the spine's and every one below it but the view's: the
    // first-person body is drawn lined up on the view's bone, so bending that too would take the bend
    // back off everything else; the view rolls by itself instead. And the arms.
    bool FindBones(uint8_t* skeleton) {
        g_spine = Skeleton::Find(skeleton, kSpine);
        g_camera = Skeleton::Find(skeleton, kCamera);
        if (g_spine < 0 || g_camera < 0 || Skeleton::Count(skeleton) > kMostBones) {
            return false;
        }
        MarkBelow(skeleton, {g_spine}, g_bends);
        MarkBelow(skeleton, {Skeleton::Find(skeleton, kLeftArm), Skeleton::Find(skeleton, kRightArm)},
                  g_arms);
        g_bends[g_camera] = g_arms[g_camera] = false;
        FindArms(skeleton);
        return true;
    }

    // A turn in the view's axes: rolled right about ahead, then pitched up about right, then turned left
    // about up.
    using ViewTurn = std::array<std::array<float, 3>, 3>;
    ViewTurn TurnInView(float yaw, float pitch, float roll) {
        const float cy = std::cos(yaw), sy = std::sin(yaw);
        const float cp = std::cos(pitch), sp = std::sin(pitch);
        const float cr = std::cos(roll), sr = std::sin(roll);
        return {{{cy * cr - sy * sp * sr, -sy * cp, cy * sr + sy * sp * cr},
                 {sy * cr + cy * sp * sr, cy * cp, sy * sr - cy * sp * cr},
                 {-cp * sr, sp, cp * cr}}};
    }

    // The arms' offset as a move in the body's axes about the view, `camera` its posed matrix.
    class ArmsMove {
    public:
        ArmsMove(const float* camera, const Offset& offset) {
            const ViewTurn turn = TurnInView(offset.yaw, offset.pitch, offset.roll);
            // The same turn in the body's axes, the view's axes being the camera's rows.
            const float shift[3] = {offset.right, offset.ahead, offset.up};
            for (int k = 0; k < 3; ++k) {
                m_pivot[k] = camera[12 + k];
                m_shift[k] = 0.0f;
                for (int j = 0; j < 3; ++j) {
                    m_pivot[k] += kPivot[j] * camera[4 * j + k];
                    m_shift[k] += shift[j] * camera[4 * j + k];
                    m_turn[k][j] = 0.0f;
                    for (int a = 0; a < 3; ++a) {
                        for (int b = 0; b < 3; ++b) {
                            m_turn[k][j] += camera[4 * a + k] * turn[a][b] * camera[4 * b + j];
                        }
                    }
                }
            }
        }

        void Apply(float* model) const {
            Turn(model);
            Turn(model + 4);
            Turn(model + 8);
            float* place = model + 12;
            for (int k = 0; k < 3; ++k) {
                place[k] -= m_pivot[k];
            }
            Turn(place);
            for (int k = 0; k < 3; ++k) {
                place[k] += m_pivot[k] + m_shift[k];
            }
        }

    private:
        void Turn(float* v) const {
            const float was[3] = {v[0], v[1], v[2]};
            for (int k = 0; k < 3; ++k) {
                v[k] = m_turn[k][0] * was[0] + m_turn[k][1] * was[1] + m_turn[k][2] * was[2];
            }
        }

        float m_turn[3][3];
        float m_pivot[3];
        float m_shift[3];
    };

    // A turn in the body's axes, row by row, taking v to t v.
    using Turn = std::array<float, 9>;

    Turn AxisAngle(const float axis[3], float angle) {
        const float c = std::cos(angle), s = std::sin(angle), k = 1.0f - c;
        const float x = axis[0], y = axis[1], z = axis[2];
        return {c + x * x * k,     x * y * k - z * s, x * z * k + y * s,
                y * x * k + z * s, c + y * y * k,     y * z * k - x * s,
                z * x * k - y * s, z * y * k + x * s, c + z * z * k};
    }

    // The least turn taking the direction of `from` to that of `to`, as its axis and angle.
    struct AxisTurn {
        float axis[3] = {0.0f, 0.0f, 1.0f};
        float angle = 0.0f;
    };

    AxisTurn Between(const float from[3], const float to[3]) {
        AxisTurn turn;
        float axis[3];
        AimingOverhaul::Cross(from, to, axis);
        const float sine = std::sqrt(AimingOverhaul::Dot(axis, axis));
        if (AimingOverhaul::Normalise(axis)) {
            std::copy_n(axis, 3, turn.axis);
            turn.angle = std::atan2(sine, AimingOverhaul::Dot(from, to));
        }
        return turn;
    }

    void TurnVector(const Turn& t, float v[3]) {
        const float was[3] = {v[0], v[1], v[2]};
        for (int k = 0; k < 3; ++k) {
            v[k] = t[3 * k] * was[0] + t[3 * k + 1] * was[1] + t[3 * k + 2] * was[2];
        }
    }

    // A posed bone turned about `centre`: its axes, and its place.
    void TurnBone(float* model, const Turn& t, const float centre[3]) {
        TurnVector(t, model);
        TurnVector(t, model + 4);
        TurnVector(t, model + 8);
        float place[3] = {model[12] - centre[0], model[13] - centre[1], model[14] - centre[2]};
        TurnVector(t, place);
        for (int k = 0; k < 3; ++k) {
            model[12 + k] = centre[k] + place[k];
        }
    }

    float Distance(const float* a, const float* b) {
        const float d[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
        return std::sqrt(AimingOverhaul::Dot(d, d));
    }

    // How far the hand's axes in `to` are rolled about the unit `axis` from those in `from`.
    float RollAbout(const float* from, const float* to, const float axis[3]) {
        // The hand's axis that lies most across the forearm.
        int across = 0;
        for (int k = 1; k < 3; ++k) {
            if (std::abs(AimingOverhaul::Dot(from + 4 * k, axis)) <
                std::abs(AimingOverhaul::Dot(from + 4 * across, axis))) {
                across = k;
            }
        }
        float a[3];
        float b[3];
        for (int k = 0; k < 3; ++k) {
            a[k] = from[4 * across + k] - axis[k] * AimingOverhaul::Dot(from + 4 * across, axis);
            b[k] = to[4 * across + k] - axis[k] * AimingOverhaul::Dot(to + 4 * across, axis);
        }
        float cross[3];
        AimingOverhaul::Cross(a, b, cross);
        return std::atan2(AimingOverhaul::Dot(cross, axis), AimingOverhaul::Dot(a, b));
    }

    // Bends one arm, `side` 0 the left, so its hand lands where `move` takes it with the gun while
    // its shoulder stays, the elbow keeping the side the animation bent it to and the forearm's
    // twist bones sharing the wrist's roll by how far along it they are.
    void BendArm(uint8_t* skeleton, int side, const ArmsMove& move) {
        const Arm& arm = g_armJoints[side];
        const float* upper = Skeleton::At(skeleton, arm.upper).model;
        const float* forearm = Skeleton::At(skeleton, arm.forearm).model;
        float handFrom[16];
        std::copy_n(Skeleton::At(skeleton, arm.hand).model, 16, handFrom);
        float handTo[16];
        std::copy_n(handFrom, 16, handTo);
        move.Apply(handTo);

        const float upperLength = Distance(upper + 12, forearm + 12);
        const float foreLength = Distance(forearm + 12, handFrom + 12);
        float shoulder[3] = {upper[12], upper[13], upper[14]};
        float reach[3] = {handTo[12] - shoulder[0], handTo[13] - shoulder[1], handTo[14] - shoulder[2]};
        float distance = std::sqrt(AimingOverhaul::Dot(reach, reach));
        // Out of reach, the shoulder comes along by what is missing.
        float shift[3] = {};
        const float most = kMostStretch * (upperLength + foreLength);
        if (distance > most) {
            for (int k = 0; k < 3; ++k) {
                shift[k] = reach[k] * (distance - most) / distance;
                shoulder[k] += shift[k];
                reach[k] -= shift[k];
            }
            distance = most;
        }
        distance = (std::max)(distance, std::abs(upperLength - foreLength) + 1e-4f);
        float along[3] = {reach[0], reach[1], reach[2]};
        if (!AimingOverhaul::Normalise(along)) {
            return;
        }
        const float elbowFrom[3] = {forearm[12] + shift[0], forearm[13] + shift[1], forearm[14] + shift[2]};
        const float wristFrom[3] = {handFrom[12] + shift[0], handFrom[13] + shift[1], handFrom[14] + shift[2]};
        float bend[3] = {elbowFrom[0] - shoulder[0], elbowFrom[1] - shoulder[1], elbowFrom[2] - shoulder[2]};
        const float onLine = AimingOverhaul::Dot(bend, along);
        for (int k = 0; k < 3; ++k) {
            bend[k] -= along[k] * onLine;
        }
        if (!AimingOverhaul::Normalise(bend)) {
            return;
        }
        const float out = (upperLength * upperLength - foreLength * foreLength + distance * distance) /
                          (2.0f * distance);
        const float off = std::sqrt((std::max)(upperLength * upperLength - out * out, 0.0f));
        float elbowTo[3];
        for (int k = 0; k < 3; ++k) {
            elbowTo[k] = shoulder[k] + along[k] * out + bend[k] * off;
        }

        const float upperWas[3] = {elbowFrom[0] - shoulder[0], elbowFrom[1] - shoulder[1], elbowFrom[2] - shoulder[2]};
        const float upperIs[3] = {elbowTo[0] - shoulder[0], elbowTo[1] - shoulder[1], elbowTo[2] - shoulder[2]};
        const Turn upperTurn = [&] {
            const AxisTurn t = Between(upperWas, upperIs);
            return AxisAngle(t.axis, t.angle);
        }();
        float foreWas[3] = {wristFrom[0] - shoulder[0], wristFrom[1] - shoulder[1], wristFrom[2] - shoulder[2]};
        TurnVector(upperTurn, foreWas);
        for (int k = 0; k < 3; ++k) {
            foreWas[k] += shoulder[k] - elbowTo[k];
        }
        float foreIs[3] = {handTo[12] - elbowTo[0], handTo[13] - elbowTo[1], handTo[14] - elbowTo[2]};
        const AxisTurn foreAxisTurn = Between(foreWas, foreIs);
        const Turn foreTurn = AxisAngle(foreAxisTurn.axis, foreAxisTurn.angle);
        const Turn halfForeTurn = AxisAngle(foreAxisTurn.axis, 0.5f * foreAxisTurn.angle);

        // The wrist's roll left over once the forearm is turned, which its twist bones share.
        if (!AimingOverhaul::Normalise(foreIs)) {
            return;
        }
        float handTurned[16];
        std::copy_n(handFrom, 16, handTurned);
        TurnBone(handTurned, upperTurn, shoulder);
        TurnBone(handTurned, foreTurn, elbowTo);
        const float roll = RollAbout(handTurned, handTo, foreIs);

        const uint32_t count = Skeleton::Count(skeleton);
        for (uint32_t i = 0; i < count; ++i) {
            if (g_armOf[i] != side) {
                continue;
            }
            float* model = Skeleton::At(skeleton, i).model;
            if (g_partOf[i] == Part::Hand) {
                move.Apply(model);
                continue;
            }
            for (int k = 0; k < 3; ++k) {
                model[12 + k] += shift[k];
            }
            if (g_partOf[i] == Part::Shoulder) {
                continue;
            }
            TurnBone(model, upperTurn, shoulder);
            if (g_partOf[i] == Part::Upper) {
                if (static_cast<int>(i) == arm.elbow) {
                    TurnBone(model, halfForeTurn, elbowTo);
                }
                continue;
            }
            TurnBone(model, foreTurn, elbowTo);
            const float onForearm[3] = {model[12] - elbowTo[0], model[13] - elbowTo[1], model[14] - elbowTo[2]};
            const float share = std::clamp(AimingOverhaul::Dot(onForearm, foreIs) / foreLength, 0.0f, 1.0f);
            TurnBone(model, AxisAngle(foreIs, roll * share), elbowTo);
        }
    }

    // The pose to apply to the player's skeleton: the lean's bend about the spine's unbent place,
    // and the arms' move about the view's bone as bent. False when there is none to apply.
    struct Applied {
        Pose pose;
        float pivot[3];
        float camera[16];
    };

    // Whether the skeleton still has the bones followed: it can be torn down while its address is held.
    bool Intact(uint8_t* skeleton) {
        const uint32_t count = Skeleton::Count(skeleton);
        return g_spine >= 0 && g_camera >= 0 && count > static_cast<uint32_t>((std::max)(g_spine, g_camera));
    }

    bool Prepare(uint8_t* skeleton, Applied& out) {
        if (GetTickCount64() - g_followed > kStaleMilliseconds || !Intact(skeleton)) {
            return false;
        }
        out.pose = g_poses[g_current];
        if (out.pose == Pose{}) {
            return false;
        }
        std::copy_n(Skeleton::At(skeleton, g_camera).model, 16, out.camera);
        if (out.pose.bend.angle != 0.0f) {
            // The spine's place before the bend: the animation's own, where the bone still holds the pose.
            const float* spine = Skeleton::At(skeleton, g_spine).model;
            const float* unbent = StillWritten(g_spine, spine) ? g_animated[g_spine].data() : spine;
            std::copy_n(unbent + 12, 3, out.pivot);
            AimingOverhaul::Lean::Apply(out.camera, out.pivot, out.pose.bend);
        }
        return true;
    }

    // A turn about the pivot as ArmsMove turns it, then moved back so `point`, in the view's axes,
    // stays put.
    Offset About(const float point[3], float yaw, float pitch, float roll) {
        const ViewTurn turn = TurnInView(yaw, pitch, roll);
        float from[3];
        float moved[3];
        for (int j = 0; j < 3; ++j) {
            from[j] = point[j] - kPivot[j];
        }
        for (int a = 0; a < 3; ++a) {
            moved[a] = from[a] - (turn[a][0] * from[0] + turn[a][1] * from[1] + turn[a][2] * from[2]);
        }
        return {yaw, pitch, roll, moved[0], moved[1], moved[2]};
    }
}

AimingOverhaul::Body::Offset AimingOverhaul::Body::AboutGun(float yaw, float pitch) {
    return About(kGunMiddle, yaw, pitch, 0.0f);
}

AimingOverhaul::Body::Offset AimingOverhaul::Body::AboutGrip(float yaw, float pitch, float roll) {
    const float grip[3] = {g_hand[0], g_hand[1], g_hand[2]};
    return About(grip, yaw, pitch, roll);
}

AimingOverhaul::Body::Offset AimingOverhaul::Body::AboutEye(float pitch, float yaw) {
    constexpr float kEye[3] = {};
    return About(kEye, yaw, pitch, 0.0f);
}

void AimingOverhaul::Body::Displaced(const Offset& offset, const float eye[3], const float right[3],
                                    const float forward[3], const float up[3], float point[3]) {
    const float* axes[3] = {right, forward, up};
    const ViewTurn turn = TurnInView(offset.yaw, offset.pitch, offset.roll);
    const float shift[3] = {offset.right, offset.ahead, offset.up};
    // In the view's axes, from the pivot, turned and moved; then back to the world.
    float from[3];
    for (int j = 0; j < 3; ++j) {
        from[j] = -kPivot[j];
        for (int k = 0; k < 3; ++k) {
            from[j] += (point[k] - eye[k]) * axes[j][k];
        }
    }
    for (int k = 0; k < 3; ++k) {
        point[k] = eye[k];
        for (int j = 0; j < 3; ++j) {
            float turned = shift[j] + kPivot[j];
            for (int b = 0; b < 3; ++b) {
                turned += turn[j][b] * from[b];
            }
            point[k] += turned * axes[j][k];
        }
    }
}

void AimingOverhaul::Body::Follow(uint8_t* pawn) {
    // The arms reach for the gun, shoulders kept, while it is held up to be looked at; and hold it
    // still to the eye down a scope held so, but for the scope's own lag.
    const Pose pose = {Lean::Posed(),
                       (Place::Posed() + Ready::Posed() + Wall::Posed() + Inspect::Posed() + Inertia::Posed() +
                        Recoil::Posed() + ShotShake::Posed() + SightTurn::Posed()) *
                           (1.0f - Eyepiece::Holding()) +
                       ScopeInertia::Posed() + StanceDip::Posed(),
                       Inspect::Blocked()};
    uint8_t* skeleton = Skeleton::Of(pawn, !(pose == g_poses[g_current]));
    if (skeleton != g_skeleton) {
        g_skeleton = nullptr;
        if (skeleton == nullptr || !FindBones(skeleton)) {
            return;
        }
        g_skeleton = skeleton;
    }
    const int next = 1 - g_current;
    g_poses[next] = pose;
    g_current = next;
    g_followed = GetTickCount64();
    g_cameraBinding = Aim::CameraBinding();
}

void AimingOverhaul::Body::Forget() {
    g_skeleton = nullptr;
    g_cameraBinding = nullptr;
    g_followed = 0;
}

bool AimingOverhaul::Body::Found() {
    return g_skeleton != nullptr;
}

void AimingOverhaul::Body::OnPosed(uint8_t* skeleton) {
    if (skeleton != g_skeleton || !Intact(skeleton)) {
        return;
    }
    MeasureHand(skeleton);
    Applied applied;
    if (!Prepare(skeleton, applied)) {
        return;
    }
    const Pose& pose = applied.pose;
    const bool bent = pose.bend.angle != 0.0f;
    const bool moved = !(pose.arms == Offset{});
    const ArmsMove move(applied.camera, pose.arms);
    const uint32_t count = Skeleton::Count(skeleton);
    // An arm that reaches is bent once the lean has had all its bones.
    for (uint32_t i = g_spine; i < count; ++i) {
        const bool bends = bent && g_bends[i];
        const bool reaches = moved && pose.reach && g_armOf[i] >= 0;
        const bool moves = moved && g_arms[i] && !reaches;
        if (!bends && !moves && !reaches) {
            continue;
        }
        float* model = Skeleton::At(skeleton, i).model;
        if (StillWritten(i, model)) {
            std::copy_n(g_animated[i].begin(), 16, model);
        } else {
            std::copy_n(model, 16, g_animated[i].begin());
        }
        if (bends) {
            Lean::Apply(model, applied.pivot, pose.bend);
        }
        if (moves) {
            move.Apply(model);
        }
        if (!reaches) {
            std::copy_n(model, 16, g_written[i].begin());
        }
    }
    if (!moved || !pose.reach) {
        return;
    }
    for (int side = 0; side < 2; ++side) {
        if (g_armJoints[side].hand >= 0) {
            BendArm(skeleton, side, move);
        }
    }
    for (uint32_t i = g_spine; i < count; ++i) {
        if (g_armOf[i] >= 0) {
            std::copy_n(Skeleton::At(skeleton, i).model, 16, g_written[i].begin());
        }
    }
}

bool AimingOverhaul::Body::OnAttached(uint8_t* skeleton, int bone, uint8_t* child, float* model) {
    Applied applied;
    if (skeleton != g_skeleton || bone != g_camera || !Prepare(skeleton, applied)) {
        return false;
    }
    const Pose& pose = applied.pose;
    const bool bent = pose.bend.angle != 0.0f;
    const bool moved = child != g_cameraBinding && !(pose.arms == Offset{});
    if (bent) {
        Lean::Apply(model, applied.pivot, pose.bend);
    }
    if (moved) {
        ArmsMove(applied.camera, pose.arms).Apply(model);
    }
    return bent || moved;
}

void AimingOverhaul::Body::MoveShot(uint8_t* pawn, float origin[3], float direction[3]) {
    uint8_t* skeleton = g_skeleton;
    Applied applied;
    if (skeleton == nullptr || !Prepare(skeleton, applied) || applied.pose.bend.angle == 0.0f) {
        return;
    }
    const float* view = Skeleton::At(skeleton, g_camera).model;
    const float shift[3] = {applied.camera[12] - view[12], applied.camera[13] - view[13],
                            applied.camera[14] - view[14]};
    float moved[3];
    if (Pawn::ToWorld(pawn, shift, moved)) {
        for (int k = 0; k < 3; ++k) {
            origin[k] += moved[k];
        }
    }
    if (direction == nullptr) {
        return;
    }
    // Its share along each of the view's axes, laid along the bent view's.
    float turned[3] = {};
    for (int a = 0; a < 3; ++a) {
        float from[3];
        float to[3];
        if (!Pawn::ToWorld(pawn, view + 4 * a, from) || !Pawn::ToWorld(pawn, applied.camera + 4 * a, to)) {
            return;
        }
        const float share = Dot(direction, from);
        for (int k = 0; k < 3; ++k) {
            turned[k] += share * to[k];
        }
    }
    if (Normalise(turned)) {
        std::copy(turned, turned + 3, direction);
    }
}
