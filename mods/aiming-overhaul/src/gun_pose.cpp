// The gun in hand placed off the camera as it is drawn. See gun_pose.h.
#include "gun_pose.h"

#include "engine/camera_ring.h"
#include "engine/com.h"
#include "engine/frame.h"
#include "math3.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <map>

namespace {
    using AimingOverhaul::GunPose::Pose;
    using AimingOverhaul::Frame::kNever;

    // The gun's vertex shader places a point p of a part at c0..c3 applied to
    // (T - camera) - camera fraction + world fraction + R p: the camera's place and its fraction, and
    // the part's world matrix, a row of R with T's coordinate in w in each of three registers, and its
    // fraction.
    constexpr UINT kCamera = 45;
    constexpr UINT kCameraFraction = 59;
    constexpr UINT kWorld = 71;
    constexpr UINT kWorldFraction = 77;
    // The gun's own vertices are 32 bytes each, the arms' 40.
    constexpr UINT kGunStride = 32;

    // A frame's camera is taken for the one the root was found with when it is this near it, as a sum
    // of differences of place and direction, and the next nearest at least this many times further.
    constexpr float kPaired = 3e-5f;
    constexpr float kRunnerUp = 2.5f;
    // A part is the gun's own when each of its axes lies along one of the root's, either way, to within
    // this cosine, as a model's parts are turned by quarter turns off its root at most. Its root is
    // learned while the part moves less than kSteady metres off the camera in a frame, and trusted
    // once kTrusted frames agree to within kAgreed metres; kMostFrames make the average.
    constexpr float kAlong = 0.9995f;
    constexpr float kSteady = 2e-3f;
    constexpr uint32_t kTrusted = 8;
    constexpr double kAgreed = 3e-4;
    constexpr uint32_t kMostFrames = 240;

    struct Found {
        float eye[3];
        float forward[3];
        float root[16];
    };
    AimingOverhaul::CameraRing<Found> g_found;
    std::atomic<uint32_t> g_forgotten{0};

    struct Key {
        UINT start;
        UINT primitives;
        UINT vertices;
        auto operator<=>(const Key&) const = default;
    };

    // One of the gun's parts as drawn this frame: its place off the camera and its axes.
    struct Part {
        Key key;
        float place[3];
        float axes[3][3];
    };
    constexpr size_t kMostParts = 48;
    Part g_parts[kMostParts] = {};
    size_t g_partCount = 0;
    uint32_t g_partsFrame = kNever;

    // Where the root lies in a part's axes and how its axes lie in them: the averages, the sum of squared
    // differences from the place's, and how many frames made them; and the part's place in the last
    // frame it was drawn.
    struct Learned {
        double mean[3] = {};
        double turn[3][3] = {};
        double squares = 0.0;
        uint32_t frames = 0;
        float last[3] = {};
        uint32_t lastFrame = kNever;
    };
    std::map<Key, Learned> g_learned;
    uint32_t g_learnedFor = 0;

    Pose g_pose = {};
    bool g_poseFound = false;
    uint32_t g_poseFrame = kNever;

    void Learn(const Part& part, const Found& found, Learned& learned) {
        const float* m = found.root;
        // turn[a][b]: root axis b along part axis a.
        double turn[3][3];
        for (int a = 0; a < 3; a++) {
            double along = 0.0;
            for (int b = 0; b < 3; b++) {
                turn[a][b] = part.axes[a][0] * m[4 * b] + part.axes[a][1] * m[4 * b + 1] + part.axes[a][2] * m[4 * b + 2];
                along = (std::max)(along, std::abs(turn[a][b]));
            }
            if (along < kAlong) {
                return;
            }
        }
        double sample[3];
        for (int a = 0; a < 3; a++) {
            sample[a] = 0.0;
            for (int i = 0; i < 3; i++) {
                const double root = static_cast<double>(m[12 + i]) - found.eye[i];
                sample[a] += (root - part.place[i]) * part.axes[a][i];
            }
        }
        // Past the most frames, the oldest's share of the spread goes as a new one comes.
        if (learned.frames < kMostFrames) {
            learned.frames++;
        } else {
            learned.squares *= (kMostFrames - 1.0) / kMostFrames;
        }
        double squares = 0.0;
        for (int a = 0; a < 3; a++) {
            const double before = sample[a] - learned.mean[a];
            learned.mean[a] += before / learned.frames;
            squares += before * (sample[a] - learned.mean[a]);
            for (int b = 0; b < 3; b++) {
                learned.turn[a][b] += (turn[a][b] - learned.turn[a][b]) / learned.frames;
            }
        }
        learned.squares += squares;
    }

    bool Trusted(const Learned& learned) {
        return learned.frames >= kTrusted &&
               std::sqrt(learned.squares / learned.frames) < kAgreed;
    }

    // Learns from this frame's parts where the root was found for the camera drawn, and places it
    // from the largest part trusted.
    bool Place(Pose& out) {
        const AimingOverhaul::Frame::Camera& camera = AimingOverhaul::Frame::WorldCamera();
        const uint32_t frame = AimingOverhaul::Frame::Number();
        if (g_partsFrame != frame) {
            return false;
        }
        const uint32_t forgotten = g_forgotten;
        if (g_learnedFor != forgotten) {
            g_learnedFor = forgotten;
            g_learned.clear();
        }
        Found found;
        float apart = 0.0f;
        float runnerUp = 0.0f;
        const bool paired = g_found.Nearest(camera, found, &apart, &runnerUp) && apart < kPaired &&
                            runnerUp > kRunnerUp * apart;
        const Part* best = nullptr;
        const Learned* bestLearned = nullptr;
        for (size_t i = 0; i < g_partCount; i++) {
            const Part& part = g_parts[i];
            Learned& learned = g_learned[part.key];
            const bool steady = learned.lastFrame + 1 == frame &&
                                std::abs(part.place[0] - learned.last[0]) + std::abs(part.place[1] - learned.last[1]) +
                                        std::abs(part.place[2] - learned.last[2]) < kSteady;
            if (paired && steady) {
                Learn(part, found, learned);
            }
            std::copy(part.place, part.place + 3, learned.last);
            learned.lastFrame = frame;
            if (Trusted(learned) && (best == nullptr || part.key.primitives > best->key.primitives)) {
                best = &part;
                bestLearned = &learned;
            }
        }
        if (best == nullptr) {
            return false;
        }
        for (int i = 0; i < 3; i++) {
            double place = best->place[i];
            for (int a = 0; a < 3; a++) {
                place += bestLearned->mean[a] * best->axes[a][i];
            }
            out.place[i] = static_cast<float>(place);
        }
        for (int b = 0; b < 3; b++) {
            float* axis = out.axes[b];
            std::fill(axis, axis + 3, 0.0f);
            for (int a = 0; a < 3; a++) {
                for (int i = 0; i < 3; i++) {
                    axis[i] += static_cast<float>(bestLearned->turn[a][b]) * best->axes[a][i];
                }
            }
            if (!AimingOverhaul::Normalise(axis)) {
                std::fill(axis, axis + 3, 0.0f);
            }
        }
        return true;
    }
}

void AimingOverhaul::GunPose::OnCameraPlaced(const float eye[3], const float forward[3], const float* root) {
    if (root == nullptr) {
        g_found.Clear();
        return;
    }
    Found found;
    std::copy(eye, eye + 3, found.eye);
    std::copy(forward, forward + 3, found.forward);
    std::copy(root, root + 16, found.root);
    g_found.Push(found);
}

void AimingOverhaul::GunPose::Forget() {
    g_forgotten++;
}

void AimingOverhaul::GunPose::OnColourDraw(IDirect3DDevice9* device, UINT startIndex, UINT primitiveCount,
                                           UINT numVertices) {
    IDirect3DVertexBuffer9* vertices = nullptr;
    UINT offset = 0;
    UINT stride = 0;
    if (FAILED(device->GetStreamSource(0, &vertices, &offset, &stride))) {
        return;
    }
    Release(vertices);
    if (stride != kGunStride) {
        return;
    }
    const uint32_t frame = Frame::Number();
    if (g_partsFrame != frame) {
        g_partsFrame = frame;
        g_partCount = 0;
    }
    // The four registers read at once, from the camera's to the world fraction's.
    constexpr UINT kRegisters = kWorldFraction + 1 - kCamera;
    float registers[4 * kRegisters];
    if (g_partCount == kMostParts || FAILED(device->GetVertexShaderConstantF(kCamera, registers, kRegisters))) {
        return;
    }
    const float* camera = registers;
    const float* cameraFraction = registers + 4 * (kCameraFraction - kCamera);
    const float* world = registers + 4 * (kWorld - kCamera);
    const float* worldFraction = registers + 4 * (kWorldFraction - kCamera);
    Part& part = g_parts[g_partCount++];
    part.key = {startIndex, primitiveCount, numVertices};
    for (int i = 0; i < 3; i++) {
        // Near the camera the difference of the two rounded places is exact.
        part.place[i] = (world[4 * i + 3] - camera[i]) - cameraFraction[i] + worldFraction[i];
        for (int k = 0; k < 3; k++) {
            part.axes[k][i] = world[4 * i + k];
        }
    }
}

bool AimingOverhaul::GunPose::Drawn(Pose& out) {
    const uint32_t frame = Frame::Number();
    if (g_poseFrame != frame) {
        g_poseFrame = frame;
        g_poseFound = Place(g_pose);
    }
    if (g_poseFound) {
        out = g_pose;
    }
    return g_poseFound;
}
