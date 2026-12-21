// The gun in hand placed off the camera as it is drawn. See gun_pose.h.
#include "gun_pose.h"

#include "dunia/entity.h"
#include "engine/aim.h"
#include "engine/camera_ring.h"
#include "engine/frame.h"
#include "engine/memory.h"
#include "engine/skeleton.h"
#include "math3.h"
#include "scopes.h"

#include <algorithm>

namespace {
    using AimingOverhaul::Field;
    using AimingOverhaul::GunPose::Pose;

    // A binding's world matrix, in the same sixteen floats as a placed one: where the engine keeps it
    // once the whole body is placed, its position now in the world.
    constexpr ptrdiff_t kBindingMatrix = 0x40;

    // The matrices the engine placed the camera's and the gun's bindings with, and whether each was
    // placed since the last camera placement.
    uint8_t* g_cameraBinding = nullptr;
    uint8_t* g_gunBinding = nullptr;
    float g_cameraPlaced[16];
    float g_gunPlaced[16];
    bool g_cameraSeen = false;
    bool g_gunSeen = false;

    struct Found {
        float eye[3];
        float forward[3];
        Pose pose;
    };
    AimingOverhaul::CameraRing<Found> g_found;

    // The gun's skeleton, looked up the first time it is needed after the weapon changes.
    uint8_t* g_weapon = nullptr;
    uint8_t* g_skeleton = nullptr;

    uint8_t* GunSkeleton(uint8_t* weapon) {
        if (weapon != g_weapon) {
            g_weapon = weapon;
            void* entity = AimingOverhaul::EntityOf(weapon);
            uint8_t* graphic = entity != nullptr
                                   ? AimingOverhaul::Component(entity, Dunia::CGraphicComponent::kClassId)
                                   : nullptr;
            g_skeleton = AimingOverhaul::Skeleton::OfGraphic(graphic);
        }
        return g_skeleton;
    }

    // `a` then `b`, each three axes of four floats then a place: the point through a, then through b.
    void Compose(const float* a, const float* b, float* out) {
        for (int r = 0; r < 3; r++) {
            for (int c = 0; c < 3; c++) {
                out[4 * r + c] = a[4 * r] * b[c] + a[4 * r + 1] * b[4 + c] + a[4 * r + 2] * b[8 + c];
            }
        }
        for (int c = 0; c < 3; c++) {
            out[12 + c] = a[12] * b[c] + a[13] * b[4 + c] + a[14] * b[8 + c] + b[12 + c];
        }
    }
}

void AimingOverhaul::GunPose::OnPlaced(const uint8_t* child, const float* placed) {
    if (child == g_cameraBinding) {
        std::copy_n(placed, 16, g_cameraPlaced);
        g_cameraSeen = true;
    } else if (child == g_gunBinding) {
        std::copy_n(placed, 16, g_gunPlaced);
        g_gunSeen = true;
    }
}

void AimingOverhaul::GunPose::OnCameraPlaced(const float eye[3], const float forward[3], bool wanted) {
    uint8_t* weapon = wanted ? Scopes::Weapon() : nullptr;
    g_cameraBinding = weapon != nullptr ? Aim::CameraBinding() : nullptr;
    g_gunBinding = weapon != nullptr ? Aim::WeaponBinding(weapon) : nullptr;
    uint8_t* skeleton = weapon != nullptr ? GunSkeleton(weapon) : nullptr;
    const bool placed = g_cameraSeen && g_gunSeen;
    g_cameraSeen = g_gunSeen = false;
    if (g_cameraBinding == nullptr || g_gunBinding == nullptr || skeleton == nullptr ||
        Skeleton::Count(skeleton) == 0 || !placed) {
        g_found.Clear();
        return;
    }
    Found found;
    std::copy(eye, eye + 3, found.eye);
    std::copy(forward, forward + 3, found.forward);
    float root[16];
    Compose(Skeleton::At(skeleton, 0).model, g_gunPlaced, root);
    // The camera's binding in the world, whose difference with the eye is how far the view is moved off it.
    const float* cameraAt = &Field<float>(g_cameraBinding, kBindingMatrix + 48);
    for (int i = 0; i < 3; i++) {
        found.pose.place[i] = root[12 + i] - g_cameraPlaced[12 + i] - (eye[i] - cameraAt[i]);
        std::copy_n(root + 4 * i, 3, found.pose.axes[i]);
        if (!Normalise(found.pose.axes[i])) {
            g_found.Clear();
            return;
        }
    }
    g_found.Push(found);
}

bool AimingOverhaul::GunPose::Drawn(Pose& out) {
    Found found;
    if (!g_found.Nearest(Frame::WorldCamera(), found)) {
        return false;
    }
    out = found.pose;
    return true;
}

void AimingOverhaul::GunPose::Forget() {
    g_weapon = nullptr;
    g_skeleton = nullptr;
}
