// The AI: damage stims and their handlers, and an agent's senses, knowledge and visibility.
#pragma once

#include "dunia/memory.h"
#include "fcse_api.h"

#include <cstddef>
#include <cstdint>

namespace Dunia::CEntityEventStims {

// The entity holder of whoever caused the stim.
inline constexpr ptrdiff_t kInstigator = 0x40;
// The stim's detail: a CStringID CRC.
inline constexpr ptrdiff_t kDetail = 0x44;
// The stim's type, a Type.
inline constexpr ptrdiff_t kType = 0x48;
// The bits of the body parts it hit, which BodyPartOf reads.
inline constexpr ptrdiff_t kBodyParts = 0x5C;

enum class Type : uint32_t {
    Pierce = 3,
    Crush = 4,
};

inline constexpr uint32_t kBodyPartTorso = 0x003;
inline constexpr uint32_t kBodyPartHead = 0x040;
inline constexpr uint32_t kBodyPartHands = 0x028;
inline constexpr uint32_t kBodyPartFeet = 0x500;
inline constexpr uint32_t kBodyPartArms = 0x014;
inline constexpr uint32_t kBodyPartLegs = 0x280;

enum class BodyPart {
    Head,
    Torso,
    Arms,
    Legs,
    Hands,
    Feet,
    None,
};

// The part the engine's location multiplier takes `bodyParts` for: it tests the torso, head, hands,
// feet, arms and legs in that order and stops at the first that has a bit set.
inline BodyPart BodyPartOf(uint32_t bodyParts) {
    if ((bodyParts & kBodyPartTorso) != 0) {
        return BodyPart::Torso;
    }
    if ((bodyParts & kBodyPartHead) != 0) {
        return BodyPart::Head;
    }
    if ((bodyParts & kBodyPartHands) != 0) {
        return BodyPart::Hands;
    }
    if ((bodyParts & kBodyPartFeet) != 0) {
        return BodyPart::Feet;
    }
    if ((bodyParts & kBodyPartArms) != 0) {
        return BodyPart::Arms;
    }
    if ((bodyParts & kBodyPartLegs) != 0) {
        return BodyPart::Legs;
    }
    return BodyPart::None;
}

inline Type TypeOf(const uint8_t* stim) {
    return static_cast<Type>(Field<uint32_t>(stim, kType));
}

inline BodyPart BodyPartOf(const uint8_t* stim) {
    return BodyPartOf(Field<uint32_t>(stim, kBodyParts));
}

}

namespace Dunia::CFCXCountersComponentPlayer {

using HandleDamageStimFn = void(__fastcall*)(void* counters, void* unused, const uint8_t* stim);
inline FCSE::Relocation<HandleDamageStimFn> HandleDamageStim{FCSE::Uplay(0x006A2880)};

}

namespace Dunia::CFCXCountersComponentAI {

using DamageHealthFn = void(__fastcall*)(void* counters, void* unused, const uint8_t* stim);
inline FCSE::Relocation<DamageHealthFn> DamageHealth{FCSE::Uplay(0x0069C9C0)};

}

namespace Dunia::CSensorySystemKB {

// The entry for the entity whose AI object id `id` points to, written to `entry`; false for none.
using GetKBEntryForEntityFn = bool(__fastcall*)(void* knowledge, void* unused, const uint32_t* id,
                                                uint8_t** entry);
inline FCSE::Relocation<GetKBEntryForEntityFn> GetKBEntryForEntity{FCSE::Uplay(0x00A235C0)};

}

namespace Dunia::CSensorySystemKBEntry {

// Bit 1 is set while the target is inside the focus cone and bit 2 while it is inside the
// peripheral one.
inline constexpr ptrdiff_t kFlags = 0x00;
// The seconds the target has been inside the focus cone, and inside the peripheral one; -1 while it
// is not.
inline constexpr ptrdiff_t kFocusSeconds = 0x0C;
inline constexpr ptrdiff_t kPeripheralSeconds = 0x10;
// Where the target was last perceived, a Vec3.
inline constexpr ptrdiff_t kPosition = 0x28;
// The target's smoothed visibility, a float.
inline constexpr ptrdiff_t kVisibility = 0x44;

}

namespace Dunia::CSensorySystem {

// The sensory system's knowledge base, a CSensorySystemKB.
inline constexpr ptrdiff_t kKnowledge = 0x24;

}

namespace Dunia::CVisibilityContext {

// The SPawnFOVPerRegion the observer sees by.
inline constexpr ptrdiff_t kCones = 0x04;
inline constexpr ptrdiff_t kObserver = 0x08;
inline constexpr ptrdiff_t kTarget = 0x0C;
// The observer's eye, a Vec3.
inline constexpr ptrdiff_t kEye = 0x10;
// The target's position, a Vec3.
inline constexpr ptrdiff_t kTargetPosition = 0x1C;
// The direction the observer looks, a Vec3.
inline constexpr ptrdiff_t kView = 0x28;
// Bytes: whether the observer is alerted, whether it is fighting, and whether it has just left a
// fight.
inline constexpr ptrdiff_t kAlerted = 0x3D;
inline constexpr ptrdiff_t kFighting = 0x3E;
inline constexpr ptrdiff_t kAfterFight = 0x3F;

}

namespace Dunia::SPawnFOVPerRegion {

// Each cone is a length in metres, then its full angle in degrees.
inline constexpr ptrdiff_t kFocusLength = 0x08;
inline constexpr ptrdiff_t kFocusAngle = 0x0C;
inline constexpr ptrdiff_t kPeripheralLength = 0x1C;
inline constexpr ptrdiff_t kPeripheralAngle = 0x20;

}

namespace Dunia::CPawnAgent {

inline constexpr size_t kGetPositionSlot = 30;
inline constexpr size_t kIsAPlayerSlot = 47;

// The agent's state: 2 is alert, 3 to 5 are the states of a fight.
inline constexpr ptrdiff_t kState = 0x274;
// The agent's special character type, 0 for an ordinary soldier.
inline constexpr ptrdiff_t kSpecialType = 0x69C;
// The distances, as floats, at which the agent sees a target fuzzily and clearly.
inline constexpr ptrdiff_t kFuzzyVisibility = 0x868;
inline constexpr ptrdiff_t kClearVisibility = 0x86C;

inline constexpr int32_t kStateAlert = 2;
inline constexpr int32_t kStateLastFight = 5;

using GetPositionFn = const float*(__fastcall*)(const void* agent, void* unused, float* out);
using IsAPlayerFn = bool(__fastcall*)(const void* agent, void* unused);

// The agent's position, written to `out` and returned.
inline const float* GetPosition(const void* agent, float (&out)[3]) {
    return Slot<GetPositionFn>(agent, kGetPositionSlot)(agent, nullptr, out);
}

inline bool IsAPlayer(const void* agent) {
    return Slot<IsAPlayerFn>(agent, kIsAPlayerSlot)(agent, nullptr);
}

}
