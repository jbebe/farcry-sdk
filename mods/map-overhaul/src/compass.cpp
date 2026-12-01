#include "compass.h"

#include "engine.h"
#include "fcse_api.h"
#include "frames.h"

#include <algorithm>
#include <atomic>
#include <utility>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace MapOverhaul::Compass {

namespace {
    using Engine::Field;
    using GadgetItemFn = void(__fastcall*)(uint8_t* strategy, void* unused, uint8_t* item, uint8_t* pawn);

    // CGadgetMapStrategy's EquipGadgetItem and UnequipGadgetItem(TEntityHandle, CPawn*): the map's compass put in
    // the hand, shown and given the hand's near plane, or taken back. The handle comes by value: the caller adds
    // a reference and the callee lets go of it.
    FCSE::Relocation<GadgetItemFn> g_equip{FCSE::Pattern(
        "53 56 8B 74 24 0C 57 8B 7E 0C 8B D9 8B CF E8 ?? ?? ?? ?? 83 3D ?? ?? ?? ?? 00 75 07 33 C9 E8 ?? ?? "
        "?? ?? 68 ?? ?? ?? ?? 8B CF E8")};
    FCSE::Relocation<GadgetItemFn> g_unequip{FCSE::Pattern(
        "55 8B EC 83 E4 F0 83 EC 14 53 56 8B 75 08 57 8B 7E 0C 8B CF E8 ?? ?? ?? ?? 83 3D ?? ?? ?? ?? 00 75 "
        "07 33 C9 E8 ?? ?? ?? ?? 68 ?? ?? ?? ?? 8B CF E8 ?? ?? ?? ?? 8B 5D 0C 53 8B C8 E8")};

    // The map strategy's CompassEntity handle, a handle's count of holders, and the pawn's handle of its own.
    constexpr ptrdiff_t kStrategyCompass = 0x108;
    constexpr ptrdiff_t kHandleCount = 0x08;
    constexpr ptrdiff_t kPawnEntity = 0x08;
    constexpr uint32_t kGraphicComponent = FCSE::Crc32("CGraphicComponent");
    constexpr uint32_t kHands[2] = {FCSE::Crc32("R Hand"), FCSE::Crc32("L Hand")};
    // The compass's bones: its root, its frame and its needle. The layer shrinks the multiplayer marks' parts.
    constexpr uint32_t kRoot = FCSE::Crc32("CompassMulti");
    constexpr uint32_t kFrame = FCSE::Crc32("CompassFrame");
    constexpr uint32_t kNeedle = FCSE::Crc32("DirectionMarker");
    // Where the frame and the needle sit from the root, which the map's animation hangs on the hand where it hangs
    // the GPS: the needle 6 cm below the GPS's arrow along its length, the thumb on the lid, its dial where the
    // GPS's screen faced. And the root's place in the right hand in the map's idle, where a vehicle's binding to
    // the hand leaves the root itself.
    constexpr float kFrameSeat[16] = {
        1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.01475f, -0.00144f, 0.00282f, 1.0f,
    };
    constexpr float kNeedleSeat[16] = {
        1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.01579f, -0.00167f, 0.00275f, 1.0f,
    };
    constexpr float kRootInHand[16] = {
        -0.77551f, -0.17861f, 0.60555f, 0.0f,
        0.60651f,  0.05556f,  0.79313f, 0.0f,
        -0.1753f,  0.98235f,  0.06524f, 0.0f,
        0.08994f,  0.03771f,  0.01755f, 1.0f,
    };
    // The same in the left hand: mirrored across the body, whose rest pose is symmetric, the compass's side axis, x,
    // turned back so it is not mirrored itself.
    constexpr float kRootInLeftHand[16] = {
        0.77551f,  0.17861f, 0.60555f,  0.0f,
        0.60651f,  0.05557f, -0.79313f, 0.0f,
        -0.17531f, 0.98235f, -0.06524f, 0.0f,
        0.08994f,  0.03771f, -0.01755f, 1.0f,
    };
    // The compass's frame on the hand it is bound to: the hand's own.
    alignas(16) constexpr float kOnHand[16] = {
        1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f,
    };
    // The scale a hidden part is posed at.
    constexpr float kHidden = 1e-4f;
    // The card swings slowly after the heading on a damped spring: its rate, radians a second, and its damping,
    // round to north 1.2 s after a turn, a sixth past it and settled in under 3 s; and the longest step it takes.
    constexpr float kSwing = 2.0f;
    constexpr float kDamping = 0.5f;
    constexpr float kLongestStep = 0.1f;
    constexpr float kTurn = 6.2831853f;

    // The compass's skeleton and its bones, set on the game thread once its bones are found; whether it is to
    // show, whether the plugin equipped it and bound it to the hand, and the card's turn from north.
    std::atomic<uint8_t*> g_skeleton{nullptr};
    int g_root = -1;
    int g_frame = -1;
    int g_needle = -1;
    std::atomic<bool> g_shown{false};
    std::atomic<bool> g_bound{false};
    std::atomic<bool> g_left{false};
    std::atomic<float> g_card{0.0f};
    // On the game thread: whether the plugin shows it in the hand, and the card's speed, radians a second.
    bool g_showing = false;
    float g_cardSpeed = 0.0f;

    bool FindBones(uint8_t* skeleton) {
        g_root = Engine::FindBone(skeleton, kRoot);
        g_frame = Engine::FindBone(skeleton, kFrame);
        g_needle = Engine::FindBone(skeleton, kNeedle);
        return std::min({g_root, g_frame, g_needle}) >= 0;
    }

    // A bone of the root's set on its seat, its frame in the root's too, so posing it again from there keeps it.
    void Place(uint8_t* skeleton, int bone, const float* seat, const float* base, float scale) {
        float* local = Engine::Local(skeleton, bone);
        std::copy_n(seat, 16, local);
        for (int k = 0; k < 12; ++k) {
            local[k] *= scale;
        }
        Frames::Then(local, base, Engine::Model(skeleton, bone));
    }

    uint8_t* HandleOf(uint8_t* strategy) {
        return Field<uint8_t*>(strategy, kStrategyCompass);
    }
}

bool Install() {
    const bool found = g_equip && g_unequip && Engine::Found();
    FCSE::Logf("compass: %s", found ? "in the right hand with the folded map, its needle holding north"
                                    : "off, the map's compass calls were not found");
    return found;
}

void Update(uint8_t* strategy, bool shown, float heading, float seconds) {
    uint8_t* compass = Engine::EntityOf(HandleOf(strategy));
    uint8_t* graphic = compass != nullptr ? Engine::ComponentOf(compass, kGraphicComponent) : nullptr;
    uint8_t* skeleton = graphic != nullptr ? Engine::SkeletonOf(graphic) : nullptr;
    if (skeleton != g_skeleton) {
        g_skeleton = nullptr;
        if (skeleton != nullptr && FindBones(skeleton)) {
            g_skeleton = skeleton;
        }
    }
    // The card comes out settled on the heading, and swings after it from there.
    float card = g_card;
    if (!g_shown || !shown) {
        card = heading;
        g_cardSpeed = 0.0f;
    } else {
        const float step = std::min(seconds, kLongestStep);
        const float off = std::remainder(heading - card, kTurn);
        g_cardSpeed += (kSwing * kSwing * off - 2.0f * kDamping * kSwing * g_cardSpeed) * step;
        card = std::remainder(card + g_cardSpeed * step, kTurn);
    }
    g_card = card;
    g_shown = shown;
    // Bound to the hand in a vehicle, whose banks have no clip for it, nothing else poses it: posed here, and while
    // it shows, marked for the engine to pose too, which carries a pose on to what draws it.
    if (g_bound && g_skeleton != nullptr) {
        Pose(g_skeleton);
        if (shown) {
            Field<uint32_t>(g_skeleton, Engine::kSkeletonFlags) |= Engine::kSkeletonDirty;
        }
    }
}

void Take(uint8_t* strategy, uint8_t* pawn, bool left) {
    uint8_t* handle = HandleOf(strategy);
    uint8_t* compass = Engine::EntityOf(handle);
    uint8_t* body = Engine::EntityOf(Field<uint8_t*>(pawn, kPawnEntity));
    if (compass == nullptr || body == nullptr) {
        FCSE::Logf("compass: not put in the hand, %s", body == nullptr ? "the pawn has no body" : "the map has none");
        return;
    }
    // Equipped once: the game's own put-away and take-out leave a little more behind each time.
    g_showing = true;
    if (g_bound && g_left == left) {
        Engine::SetVisible(compass, true);
        return;
    }
    if (!g_bound) {
        ++Field<int32_t>(handle, kHandleCount);
        g_equip(strategy, nullptr, handle, pawn);
    }
    // As the game hangs a part on a hand: let go of what holds it, since a bound entity cannot be bound again, then
    // bound, which keeps where it was as its offset from the hand, and set on the hand.
    Engine::Unbind(compass);
    Engine::Bind(body, handle, kHands[left]);
    Engine::SetFrame(compass, kOnHand);
    Engine::SetVisible(compass, true);
    g_left = left;
    g_bound = true;
    FCSE::Logf("compass: in the %s hand", left ? "left" : "right");
}

void Forget() {
    g_skeleton = nullptr;
    g_bound = false;
    g_showing = false;
}

void NeedleInHand(float* out) {
    Frames::Then(kNeedleSeat, kRootInHand, out);
}

const float* RootInHand(bool left) {
    return left ? kRootInLeftHand : kRootInHand;
}

void Put(uint8_t* strategy) {
    uint8_t* compass = Engine::EntityOf(HandleOf(strategy));
    if (std::exchange(g_showing, false) && compass != nullptr) {
        Engine::SetVisible(compass, false);
    }
}

void Release(uint8_t* strategy, uint8_t* pawn) {
    if (!g_bound.exchange(false)) {
        return;
    }
    g_showing = false;
    uint8_t* handle = HandleOf(strategy);
    if (pawn != nullptr && Engine::EntityOf(handle) != nullptr) {
        ++Field<int32_t>(handle, kHandleCount);
        g_unequip(strategy, nullptr, handle, pawn);
    }
}

void GiveBackStray(uint8_t* strategy, uint8_t* pawn) {
    uint8_t* handle = HandleOf(strategy);
    uint8_t* compass = Engine::EntityOf(handle);
    if (g_bound || pawn == nullptr || compass == nullptr || !Engine::Visible(compass)) {
        return;
    }
    ++Field<int32_t>(handle, kHandleCount);
    g_unequip(strategy, nullptr, handle, pawn);
    Engine::SetVisible(compass, false);
    FCSE::Logf("compass: one left in the hand by a save given back to the game");
}

void Pose(uint8_t* skeleton) {
    if (skeleton == nullptr || skeleton != g_skeleton) {
        return;
    }
    // Bound to the hand by the plugin, the skeleton's space is the hand's, and the root is set where the map's idle
    // has it; hung there by the map's animation, the root carries the hand's hold.
    if (g_bound) {
        const float* seat = RootInHand(g_left);
        std::copy_n(seat, 16, Engine::Local(skeleton, g_root));
        std::copy_n(seat, 16, Engine::Model(skeleton, g_root));
    }
    const float* base = Engine::Model(skeleton, g_root);
    const float scale = g_shown ? 1.0f : kHidden;
    Place(skeleton, g_frame, kFrameSeat, base, scale);
    // The needle turned about the dial's axis against the card's heading, so it holds north.
    const float card = g_card, c = std::cos(card), s = std::sin(card);
    const float turn[16] = {c, s, 0.0f, 0.0f, -s, c, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f};
    float needle[16];
    Frames::Then(turn, kNeedleSeat, needle);
    Place(skeleton, g_needle, needle, base, scale);
    Engine::Enclose(skeleton);
}

}
