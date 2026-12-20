// What the game thread found for a frame, kept with the camera it was found with, so the render
// thread, which can be frames behind, takes the one found with the camera it draws.
#pragma once

#include "dunia/seqlock.h"
#include "engine/frame.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>

namespace AimingOverhaul {

// `T` has `eye` and `forward`, float[3] each, the camera it was found with. Newest first, `Lag` kept.
template <class T, size_t Lag = 4>
class CameraRing {
public:
    // Game thread.
    void Push(const T& value) {
        std::copy_backward(m_found.items, m_found.items + Lag - 1, m_found.items + Lag);
        m_found.items[0] = value;
        m_found.count = (std::min)(m_found.count + 1, Lag);
        m_published.Publish(m_found);
    }

    // Game thread: nothing found, and the render thread told so.
    void Clear() {
        if (m_found.count != 0) {
            m_found = {};
            m_published.Publish(m_found);
        }
    }

    // Render thread: the entry found nearest the camera the frame is drawn with, and if asked how far
    // its camera is from the frame's and how far the next nearest one's is, infinite for none; false
    // for none.
    bool Nearest(const Frame::Camera& camera, T& out, float* apart = nullptr, float* runnerUp = nullptr) const {
        return camera.frame == Frame::Number() && Closest(camera, out, apart, runnerUp);
    }

    // Render thread: the entry found last, which can be frames ahead of the frame drawn; false for none.
    bool Newest(T& out) const {
        Ring ring;
        if (!m_published.Latest(ring) || ring.count == 0) {
            return false;
        }
        out = ring.items[0];
        return true;
    }

    // Render thread: the same for any camera, as the one before this frame's when this frame's is not
    // yet known.
    bool Closest(const Frame::Camera& camera, T& out, float* apart = nullptr, float* runnerUp = nullptr) const {
        Ring ring;
        if (!m_published.Latest(ring) || ring.count == 0) {
            return false;
        }
        float nearest = Apart(ring.items[0], camera);
        float next = std::numeric_limits<float>::infinity();
        size_t best = 0;
        for (size_t i = 1; i < ring.count; i++) {
            const float distance = Apart(ring.items[i], camera);
            if (distance < nearest) {
                next = nearest;
                nearest = distance;
                best = i;
            } else {
                next = (std::min)(next, distance);
            }
        }
        out = ring.items[best];
        if (apart != nullptr) {
            *apart = nearest;
        }
        if (runnerUp != nullptr) {
            *runnerUp = next;
        }
        return true;
    }

private:
    struct Ring {
        size_t count;
        T items[Lag];
    };

    static float Apart(const T& item, const Frame::Camera& camera) {
        float apart = 0.0f;
        for (int i = 0; i < 3; i++) {
            apart += std::fabs(item.forward[i] - camera.direction[i]) +
                     std::fabs(item.eye[i] - camera.position[i]);
        }
        return apart;
    }

    Ring m_found = {};
    Dunia::Seqlock<Ring> m_published;
};

}
