#include "arm.h"

#include "engine.h"
#include "fcse_api.h"
#include "turns.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace MapOverhaul::Arm {

namespace {
    using namespace Turns;

    // Turns every bone a joint carries about a pivot.
    void Turn(uint8_t* body, const std::array<bool, kMostBones>& carried, const M3& turn, const V3& pivot) {
        const uint32_t count = std::min<uint32_t>(Engine::BoneCount(body), kMostBones);
        for (uint32_t i = 0; i < count; ++i) {
            if (carried[i]) {
                TurnFrame(Engine::Model(body, i), turn, pivot);
            }
        }
    }

    void Carried(uint8_t* body, int joint, std::array<bool, kMostBones>& carried) {
        carried.fill(false);
        const uint32_t count = std::min<uint32_t>(Engine::BoneCount(body), kMostBones);
        for (uint32_t i = 0; i < count; ++i) {
            const int parent = Engine::BoneParent(body, i);
            carried[i] = static_cast<int>(i) == joint || (parent >= 0 && static_cast<uint32_t>(parent) < i && carried[parent]);
        }
    }

    int FindNamed(uint8_t* body, char side, const char* name) {
        const std::string full = std::string(1, side) + " " + name;
        return Engine::FindBone(body, FCSE::Crc32(full.c_str()));
    }
}

bool Find(uint8_t* body, char side, Bones& arm) {
    arm.upperArm = FindNamed(body, side, "UpperArm");
    arm.forearm = FindNamed(body, side, "Forearm");
    arm.hand = FindNamed(body, side, "Hand");
    if (Engine::BoneCount(body) > kMostBones || std::min({arm.upperArm, arm.forearm, arm.hand}) < 0) {
        return false;
    }
    size_t joint = 0;
    for (const char* finger : {"Thumb", "Index", "Middle", "Ring", "Pinky"}) {
        for (const char* number : {"01", "02", "03"}) {
            arm.fingers[joint] = FindNamed(body, side, (std::string(finger) + number).c_str());
            if (arm.fingers[joint++] < 0) {
                return false;
            }
        }
    }
    Carried(body, arm.upperArm, arm.byUpperArm);
    Carried(body, arm.forearm, arm.byForearm);
    Carried(body, arm.hand, arm.byHand);
    return true;
}

void Reach(uint8_t* body, const Bones& arm, const float* goal, float weight) {
    if (weight <= 0.0f) {
        return;
    }
    const V3 shoulder = PlaceOf(Engine::Model(body, arm.upperArm));
    const V3 elbow = PlaceOf(Engine::Model(body, arm.forearm));
    const V3 wrist = PlaceOf(Engine::Model(body, arm.hand));
    const V3 target = wrist + (PlaceOf(goal) - wrist) * weight;
    const float upper = Length(elbow - shoulder), lower = Length(wrist - elbow);
    const float span = Length(target - shoulder);
    if (span < 1e-4f || upper < 1e-4f || lower < 1e-4f) {
        return;
    }
    // The elbow bends in the plane it bends in now, as far as the shoulder-to-goal span asks.
    const V3 toward = (target - shoulder) * (1.0f / span);
    const float reach = std::clamp(span, std::fabs(upper - lower) + 1e-3f, upper + lower - 1e-3f);
    V3 bend = (elbow - shoulder) - toward * Dot(elbow - shoulder, toward);
    if (Length(bend) < 1e-4f) {
        bend = V3{0.0f, 0.0f, -1.0f} - toward * toward[2];
    }
    bend = Unit(bend);
    const float cosine = std::clamp((upper * upper + reach * reach - lower * lower) / (2.0f * upper * reach), -1.0f, 1.0f);
    const V3 bentElbow = shoulder + (toward * cosine + bend * std::sqrt(1.0f - cosine * cosine)) * upper;
    Turn(body, arm.byUpperArm, FromTo(Unit(elbow - shoulder), Unit(bentElbow - shoulder)), shoulder);
    const V3 reached = shoulder + toward * reach;
    const V3 movedWrist = PlaceOf(Engine::Model(body, arm.hand));
    Turn(body, arm.byForearm, FromTo(Unit(movedWrist - bentElbow), Unit(reached - bentElbow)), bentElbow);
    const M3 onto = Times(AxesOf(goal), Transposed(AxesOf(Engine::Model(body, arm.hand))));
    Turn(body, arm.byHand, Partly(onto, weight), reached);
}

}
