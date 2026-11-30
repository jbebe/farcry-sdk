// The flashlight: a spot light at the player's head, switched by the Flashlight control, with a
// click.
//
// A press plays the click at once, switches the light a moment later and eases it up to full.
#include "flashlight.h"

#include "beam.h"
#include "engine/frame.h"
#include "engine/input.h"
#include "engine/light.h"
#include "engine/player.h"
#include "engine/sound.h"
#include "engine/vehicle.h"
#include "fcse_api.h"

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <iterator>
#include <numbers>
#include <optional>

namespace {
    constexpr uint32_t kToggleSignal = FCSE::Crc32("toggle_flashlight");

    // The switch, a bank of this layer's own, played through the player's own foley.
    constexpr uint32_t kClick = 0x00FA0000;
    constexpr int32_t kFoleyPlayer = 15;

    // Seconds from the click to the light switching, and for the light to come up to full.
    constexpr float kSwitchDelay = 0.2f;
    constexpr float kFadeIn = 0.1f;

    constexpr float kRange = 25.0f;
    constexpr float kIntensity = 3.0f;
    constexpr float kShadowFactor = 1.0f;
    // The player headlight's warm white.
    constexpr float kColour[] = {1.0f, 0.957f, 0.820f};

    // Where the lamp sits relative to the eye, in metres.
    constexpr float kAbove = 0.03f;
    constexpr float kRight = 0.12f;

    // Outer and inner angles in degrees, per Cone setting.
    struct Cone {
        float outer;
        float inner;
    };
    constexpr Cone kCones[] = {{30.0f, 12.0f}, {45.0f, 20.0f}, {60.0f, 30.0f}};
    static_assert(std::size(kCones) == std::size(Flashlight::kConeLabels));

    // Set on the dispatcher, spent on the frame. A press arrives once from each active action map
    // that binds the control, so a frame takes it once however many times it came.
    std::atomic<bool> g_pressed{false};

    // Settings, set before the first frame by their registration and on every change after.
    std::atomic<size_t> g_cone{0};
    std::atomic<bool> g_shadows{false};
    std::atomic<bool> g_reconfigure{false};

    // What the frame keeps between frames. A new player means a new world, which starts it over.
    void* g_owner = nullptr;
    bool g_on = false;
    bool g_wanted = false;
    // Seconds until a press switches the light; 0 when none is pending.
    float g_switchIn = 0.0f;
    float g_litFor = 0.0f;

    float Radians(float degrees) { return degrees * std::numbers::pi_v<float> / 180.0f; }

    Flashlight::Light::Spot CurrentSpot() {
        const Cone& cone = kCones[g_cone];
        return {kRange, Radians(cone.outer), Radians(cone.inner), kColour, g_shadows, kShadowFactor};
    }

    void Forget() {
        Flashlight::Light::Destroy();
        Flashlight::Beam::Off();
        g_on = false;
        g_wanted = false;
        g_switchIn = 0.0f;
    }

    void Tick(float seconds) {
        void* player = Flashlight::Player::Local();
        if (player != g_owner) {
            Forget();
            g_owner = player;
        }
        if (player == nullptr) {
            g_pressed = false;
            return;
        }
        Flashlight::Sound::Hold(kClick);

        bool toggle = g_pressed.exchange(false);
        // A vehicle switches the light off as a press would, and keeps it off.
        if (Flashlight::Vehicle::Seated()) {
            toggle = g_wanted;
        }
        if (toggle) {
            g_wanted = !g_wanted;
            Flashlight::Sound::Play(kClick, kFoleyPlayer);
            g_switchIn = kSwitchDelay;
        }

        const bool switchNow = g_switchIn > 0.0f && (g_switchIn -= seconds) <= 0.0f;
        if (switchNow && g_wanted != g_on) {
            g_on = g_wanted;
            if (g_on) {
                Flashlight::Light::Configure(CurrentSpot());
                g_litFor = 0.0f;
            }
            Flashlight::Light::SetEnabled(g_on);
        }

        if (g_reconfigure.exchange(false) && g_on) {
            Flashlight::Light::Configure(CurrentSpot());
        }

        std::optional<Flashlight::Light::Pose> pose;
        if (g_on) {
            g_litFor = std::min(g_litFor + seconds, kFadeIn);
            const float t = g_litFor / kFadeIn;
            pose = Flashlight::Light::Place(player, kIntensity * (1.0f - (1.0f - t) * (1.0f - t)), kAbove, kRight);
        }
        if (pose) {
            Flashlight::Beam::Send(*pose, CurrentSpot());
        } else {
            Flashlight::Beam::Off();
        }
    }

    void OnSignal(uint32_t signal) {
        if (signal == kToggleSignal) {
            g_pressed = true;
        }
    }
}

namespace Flashlight {

bool Install() {
    if (!Player::Install() || !Light::Install() || !Frame::Install(&Tick)) {
        return false;
    }
    // Frame placed the first hook: a refusal now would unload the plugin with it live, so these only log.
    Sound::Install();
    Vehicle::Install();
    Input::Install(&OnSignal);
    return true;
}

void SetCone(size_t cone) {
    g_cone = std::min(cone, std::size(kCones) - 1);
    g_reconfigure = true;
}

void SetShadows(bool shadows) {
    g_shadows = shadows;
    g_reconfigure = true;
}

}
