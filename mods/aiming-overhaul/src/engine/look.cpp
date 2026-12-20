// The player's look, as the input builds it once a frame, with an offset and turns of the plugin's
// own on it.
//
// See docs/docs/engine-internals/first-person-aiming.md#the-look.
#include "engine/look.h"

#include "engine/memory.h"
#include "engine/pawn.h"
#include "fcse_api.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

namespace {
    using AimingOverhaul::Field;
    using AimingOverhaul::Look::Angles;

    // CPawnInputListener::UpdateLook, __thiscall with no arguments.
    using UpdateLookFn = void(__fastcall*)(uint8_t* listener, void* unused);
    FCSE::Relocation<UpdateLookFn> g_updateLook{FCSE::Uplay(0x00143C40)};
    UpdateLookFn g_originalUpdateLook = nullptr;

    // In the pawn's data, the desired look in radians, pitch up and yaw left, kept twice.
    constexpr ptrdiff_t kDesiredPitch = 0x178;
    constexpr ptrdiff_t kDesiredYaw = 0x180;
    constexpr ptrdiff_t kDesiredAimPitch = 0x184;
    constexpr ptrdiff_t kDesiredAimYaw = 0x18C;
    constexpr ptrdiff_t kDesired[4] = {kDesiredPitch, kDesiredYaw, kDesiredAimPitch, kDesiredAimYaw};

    AimingOverhaul::Look::OffsetFn g_offset = nullptr;
    uint8_t* g_pawn = nullptr;
    Angles g_applied = {};
    Angles g_turn = {};
    float g_mouseScale = 1.0f;
    // Milliseconds the scale lasts without being set again: the camera that sets it can be taken away.
    constexpr ULONGLONG kScaleLasts = 200;
    ULONGLONG g_scaleSetAt = 0;

    void __fastcall UpdateLookDetour(uint8_t* listener, void* unused) {
        uint8_t* pawn = Field<uint8_t*>(listener, AimingOverhaul::Pawn::kListenerPawn);
        uint8_t* before = pawn != nullptr ? AimingOverhaul::Pawn::Data(pawn) : nullptr;
        // A view narrowed past the zoom the game slows the mouse for slows it further.
        const float scale = GetTickCount64() - g_scaleSetAt < kScaleLasts ? g_mouseScale : 1.0f;
        const bool slowed = before != nullptr && scale != 1.0f;
        float was[4] = {};
        if (slowed) {
            for (int i = 0; i < 4; i++) {
                was[i] = Field<float>(before, kDesired[i]);
            }
        }
        g_originalUpdateLook(listener, unused);
        if (pawn == nullptr) {
            return;
        }
        if (slowed) {
            for (int i = 0; i < 4; i++) {
                float& now = Field<float>(before, kDesired[i]);
                now = was[i] + (now - was[i]) * scale;
            }
        }
        if (pawn != g_pawn) {
            g_pawn = pawn;
            g_applied = {};
            g_turn = {};
        }
        const Angles wanted = g_offset();
        const float up = wanted.up - g_applied.up + g_turn.up;
        const float left = g_applied.right - wanted.right - g_turn.right;
        g_applied = wanted;
        g_turn = {};

        uint8_t* data = AimingOverhaul::Pawn::Data(pawn);
        Field<float>(data, kDesiredPitch) += up;
        Field<float>(data, kDesiredAimPitch) += up;
        Field<float>(data, kDesiredYaw) += left;
        Field<float>(data, kDesiredAimYaw) += left;
    }
}

bool AimingOverhaul::Look::Install(OffsetFn offset) {
    g_offset = offset;
    if (!Hook(g_updateLook.address(), &UpdateLookDetour, &g_originalUpdateLook)) {
        FCSE::ApiPointer()->Log("look: the look cannot be hooked, so the aim does not sway and "
                                "recoil does not stay");
        return false;
    }
    return true;
}

void AimingOverhaul::Look::SetMouseScale(float scale) {
    g_mouseScale = scale;
    g_scaleSetAt = GetTickCount64();
}

void AimingOverhaul::Look::Turn(Angles by) {
    g_turn.up += by.up;
    g_turn.right += by.right;
}
