// The sights window. See sights_window.h.
#include "sights_window.h"

#include "devtools_api.h"
#include "fcse_api.h"

#include <cmath>
#include <cstdio>
#include <mutex>
#include <utility>

namespace {
    using namespace WeaponCustomization;
    using GunTypes::Sight;

    constexpr float kMetresPerMillimetre = 0.001f;
    constexpr float kEyeStep = 0.05f;
    constexpr float kTiltStep = 0.005f;

    struct Offsets {
        float right = 0.0f;
        float up = 0.0f;
        float tilt = 0.0f;
        float yaw = 0.0f;
    };

    // The gun in hand's sight as the game thread built it and as the window has changed it, in metres
    // and degrees. `generation` goes up after each Publish or Clear.
    struct Gun {
        uint32_t generation = 0;
        const GunTypes::GunType* type = nullptr;
        Sight sight = Sight::Irons;
        float ironsUp = 0.0f;
        Offsets built;
        Offsets live;
        bool angleChanged = false;
    };
    std::mutex g_mutex;
    Gun g_gun;

    float Snap(float value, float step) { return std::round(value / step) * step; }

    // The values as the data keys hold them: the irons' three, or the holo's rise above the irons.
    void ValuesLine(char* line, size_t size, const Gun& gun) {
        if (gun.sight == Sight::Holo) {
            snprintf(line, size, "HoloUp %.5f   (right %.5f, tilt %.4f, turn %.4f)", gun.live.up - gun.ironsUp,
                     gun.live.right, gun.live.tilt, gun.live.yaw);
        } else {
            snprintf(line, size, "IronsRight %.5f   IronsUp %.5f   IronsPitch %.4f   IronsYaw %.4f",
                     gun.live.right, gun.live.up, gun.live.tilt, gun.live.yaw);
        }
    }
}

namespace WeaponCustomization::SightsWindow {

void Draw(void*) {
    Gun gun;
    {
        std::lock_guard lock(g_mutex);
        gun = g_gun;
    }
    if (gun.type == nullptr || (gun.sight != Sight::Irons && gun.sight != Sight::Holo)) {
        ImGui::TextUnformatted("The gun in hand has no irons or holo to tune.");
        return;
    }

    ImGui::Text("%s - %s", gun.type->archetype, gun.sight == Sight::Holo ? "holo" : "irons");

    float right = gun.live.right / kMetresPerMillimetre;
    float up = gun.live.up / kMetresPerMillimetre;
    float tilt = gun.live.tilt;
    float yaw = gun.live.yaw;
    const bool eyeMoved = ImGui::SliderFloat("Eye right (mm)", &right, -10.0f, 10.0f, "%.2f") |
                          ImGui::SliderFloat("Eye up (mm)", &up, -40.0f, 40.0f, "%.2f");
    const bool angleMoved = ImGui::SliderFloat("Tilt (degrees)", &tilt, -3.0f, 3.0f, "%.3f") |
                           ImGui::SliderFloat("Turn (degrees)", &yaw, -3.0f, 3.0f, "%.3f");
    const bool reset = ImGui::Button("Reset");

    if (eyeMoved || angleMoved || reset) {
        std::lock_guard lock(g_mutex);
        if (g_gun.generation == gun.generation) {
            if (reset) {
                g_gun.live = g_gun.built;
            } else {
                g_gun.live.right = Snap(right, kEyeStep) * kMetresPerMillimetre;
                g_gun.live.up = Snap(up, kEyeStep) * kMetresPerMillimetre;
                g_gun.live.tilt = Snap(tilt, kTiltStep);
                g_gun.live.yaw = Snap(yaw, kTiltStep);
            }
            g_gun.angleChanged |= angleMoved || reset;
            gun = g_gun;
        }
    }

    char line[160];
    ValuesLine(line, sizeof line, gun);
    ImGui::InputText("##values", line, sizeof line, ImGuiInputTextFlags_ReadOnly);
}

void Clear() {
    std::lock_guard lock(g_mutex);
    g_gun.type = nullptr;
    ++g_gun.generation;
}

void Publish(const GunTypes::GunType& type, Sight sight, float right, float up, float ironsUp,
             float tilt, float yaw) {
    std::lock_guard lock(g_mutex);
    g_gun.type = &type;
    g_gun.sight = sight;
    g_gun.ironsUp = ironsUp;
    g_gun.built = {right, up, tilt, yaw};
    g_gun.live = g_gun.built;
    g_gun.angleChanged = false;
    ++g_gun.generation;
}

void Follow(void* entity, float& right, float& up) {
    float tilt, yaw;
    {
        std::lock_guard lock(g_mutex);
        if (g_gun.type == nullptr) {
            return;
        }
        right = g_gun.live.right;
        up = g_gun.live.up;
        tilt = g_gun.live.tilt;
        yaw = g_gun.live.yaw;
        if (!std::exchange(g_gun.angleChanged, false)) {
            return;
        }
    }
    const FCSE_PluginAPI* api = FCSE::ApiPointer();
    api->EntityData->SetFloat(entity, "AimingOverhaul.SightPitch", tilt);
    api->EntityData->SetFloat(entity, "AimingOverhaul.SightYaw", yaw);
    api->Send("AimingOverhaul.GunChanged", nullptr, 0);
}

}
