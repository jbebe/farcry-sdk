// The weapon in hand's sight as its archetype's data describes it: a magnifying scope whose lens shows
// the zoomed view, or a holographic sight seen through.
#pragma once

#include <cstdint>

namespace AimingOverhaul::Scopes {

struct Scope {
    // The reticle's image under bin\plugins: square, its centre on the scope's axis and its edge on
    // the lens's.
    char reticle[96];
    // Whether the reticle is lit from within, as a holographic sight's is.
    bool lit;
    // A magnifying scope's ocular lens in the gun's model space: its centre, metres, facing -y along
    // the scope's axis, and its radius. A radius of nought is no lens.
    float ocular[3];
    float ocularRadius;
    // Whether the gun moves on its own down the scope, as a short carbine scope is held, rather than
    // being held still to the eye, as a sniper's is.
    bool free = false;
    // Whether the gun has no sight picture of the game's for the scope, which is another gun's, so
    // that it is seen in its lens or not at all.
    bool borrowed = false;
    // The scope's exit pupil's diameter in millimetres: its objective's over its magnification.
    float exitPupil = 6.0f;
    // What the lens's coating lets through of each colour, a little less light with a faint green.
    float tint[3] = {0.92f, 0.96f, 0.93f};
    // Whether the sight is seen through: a holographic sight fitted to the gun, drawn as a reticle
    // in `window` while the gun stays drawn.
    bool holo = false;
    // The holo window's inner opening in the gun's model space: its centre, facing +y, and half
    // sizes, in metres.
    struct Window {
        float x, y, z;
        float halfWidth, halfHeight;
    } window = {};

    bool Lens() const { return !holo && ocularRadius > 0.0f; }
    // The exit pupil's radius in metres.
    float ExitPupilRadius() const { return 0.0005f * exitPupil; }
};

// Follows the weapon in hand, or null, once a frame on the game thread, reading its sight each time
// it changes, or its data does (`dataChanged`). Its sight, or null.
const Scope* Follow(uint8_t* weapon, bool dataChanged);

// The weapon in hand's sight as last followed.
const Scope* InHand();

// The weapon in hand as last followed.
uint8_t* Weapon();

// Game thread, as the world unloads: the weapon and its sight are let go, being freed.
void Forget();

}
