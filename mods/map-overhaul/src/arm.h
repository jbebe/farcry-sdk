// An arm of the posed body bent so its hand comes to a frame: the shoulder kept where the game has it, the elbow
// bending in the plane it bends in now. Frames are 4x4 rows in the body's frame.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace MapOverhaul::Arm {

inline constexpr size_t kMostBones = 256;
inline constexpr size_t kFingerJoints = 15;

struct Bones {
    int upperArm = -1;
    int forearm = -1;
    int hand = -1;
    // Each finger's joints, thumb to little finger, in the same order on either side.
    std::array<int, kFingerJoints> fingers = {};
    // Each joint and every bone below it, which it carries along.
    std::array<bool, kMostBones> byUpperArm = {};
    std::array<bool, kMostBones> byForearm = {};
    std::array<bool, kMostBones> byHand = {};
};

// The left arm, side 'L', or the right, 'R', found in the body's skeleton; false if a bone is missing.
bool Find(uint8_t* body, char side, Bones& arm);

// The arm bent so the hand comes to `goal`, as far as `weight`, 0 to 1, from the game's own pose; a goal out of
// reach is held at the arm's length toward it.
void Reach(uint8_t* body, const Bones& arm, const float* goal, float weight);

}
