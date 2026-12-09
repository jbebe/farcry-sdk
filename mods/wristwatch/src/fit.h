// Written by model\build-model.ps1 from model\mount.json and model\fit.py's measurements: do not edit.
#pragma once

#include <cstdint>

namespace Wristwatch::Fit {

// The watch root's frame on the forearm bone `L D Forearm twist U`, 4x4 rows, the place last.
inline constexpr float kMount[16] = {
    1.000000f, 0.000001f, -0.000001f, 0.000000f,
    -0.000001f, 0.996782f, -0.080160f, 0.000000f,
    0.000001f, 0.080160f, 0.996782f, 0.000000f,
    0.058312f, -0.026884f, 0.003410f, 1.000000f,
};

// Metres by the CRC-32 of the first-person arms' model path: the offset along the dial's normal, negative toward
// the arm, and the strap's shift across the wrist toward the case.
struct Seat {
    uint32_t avatar;
    float offset;
    float strap;
};
inline constexpr Seat kSeats[] = {
    {0x6929E9EBu, 0.0000f, 0.0030f}, // graphics\actors\buddy_andrehyppolite\andrehyppolite_avatar.xbg
    {0x346B3DD8u, 0.0000f, 0.0030f}, // graphics\actors\buddy_frankbilders\frankbilders_avatar.xbg
    {0xDD8EA3B0u, 0.0000f, 0.0000f}, // graphics\actors\buddy_hakimechebbi\hakimechebbi_avatar.xbg
    {0x03FDCFC7u, 0.0000f, 0.0000f}, // graphics\actors\buddy_josipidromeno\josipidromeno_avatar.xbg
    {0xC59C308Au, 0.0000f, 0.0030f}, // graphics\actors\buddy_martyalencar\martyalencar_avatar.xbg
    {0xE845757Du, 0.0000f, 0.0030f}, // graphics\actors\buddy_paulferenc\paulferenc_avatar.xbg
    {0x3E349799u, 0.0000f, 0.0000f}, // graphics\actors\buddy_quarbani\quarbani_avatar.xbg
    {0x7F67608Fu, 0.0000f, 0.0030f}, // graphics\actors\buddy_warrenclyde\warrenclyde_avatar.xbg
    {0x3A437619u, 0.0000f, 0.0030f}, // graphics\actors\buddy_xianyongbai\xianyongbai_avatar.xbg
    {0x1519F107u, 0.0059f, 0.0000f}, // graphics\characters\buddies\warren\warren_avatar.xbg
};

}
