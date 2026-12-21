// How far each weapon is moved from the game's hold at the hip and down each sight and how its shots shake
// the view, how much of the sway is left down the sights, and how dirt in the eye and being hit look,
// kept in bin\aiming-overhaul.ini and edited in Aiming Overhaul's window in DevTools' overlay.
#pragma once

#include <cstdint>

namespace AimingOverhaul::Tuning {

// Degrees for each newton-second of a round's push, and seconds.
struct Values {
    float kickPerImpulse = 0.149f;
    float kickTime = 0.4f;
    float kickDelay = 0.1f;
    float rollPerImpulse = 0.103f;
    float rollCycle = 0.08f;
    float rollFade = 0.11f;
    // How far full auto's shake points the arms off at its most, in times the gun's own kick; its
    // spread grows by the same share.
    float shake = 1.5f;
    // How far full auto pulls the gun back at its most, in metres, and how much wider each round
    // kicks the field of view, in percent.
    float pullBack = 0.03f;
    float fovKick = 1.5f;
    // How far a single shot knocks the gun back, in metres, and how much wider it kicks the field
    // of view, in percent; and the seconds both take to come back.
    float kickBack = 0.0f;
    float kickWiden = 0.0f;
    float kickReturn = 0.18f;
    // How far the arms and gun are moved from the game's own hold, in metres, toward the eye and up:
    // at the hip, down the irons, down a holo on top of the irons', and the eye's place down a scope
    // toward its lens.
    float hipCloser = 0.0f;
    float hipUp = 0.0f;
    float ironsCloser = 0.0f;
    float ironsUp = 0.0f;
    float holoCloser = 0.0f;
    float holoUp = 0.0f;
    float scopeCloser = 0.0f;
};

// How much of the sway down the sights is left, standing and crouched, and how many times narrower
// the view is down every sight than at the hip, the seconds the world around a scope's lens takes
// to blur once it comes up, how far it blurs in pixels of a 1080-line screen and how bright it is
// against the world as drawn, how much a scope held to the eye lags the look, and focusing down the iron sights: the view
// narrowed to this many times the hip view's magnification over this many seconds, the edges this dark;
// the same for every weapon.
struct SightsLook {
    float standing = 0.5f;
    float crouched = 0.5f;
    float zoom = 1.1f;
    float scopeBlur = 1.2f;
    float surroundingsBlur = 5.0f;
    float surroundingsBrightness = 0.85f;
    float scopeInertia = 1.0f;
    float focusZoom = 2.0f;
    float focusTime = 2.0f;
    float focusDarkness = 0.9f;
};

const SightsLook& Sights();

// How dirt in the eye looks and how near a round has to land to throw it, the same for every
// weapon.
struct DirtLook {
    float size = 0.5f;
    float darkness = 0.7f;
    float blur = 10.0f;
    float clear = 3.0f;
    float range = 3.0f;
};

const DirtLook& DirtInTheEye();

// How a hit on the player looks, the same for every weapon: the punch it gives the view, in metres,
// degrees and seconds; the vignette and the whole view's dimming after it, which a head hit gives in
// full; and a head hit's double image.
struct HitLook {
    float back = 0.08f;
    float down = 5.0f;
    float peak = 0.07f;
    float vignette = 0.98f;
    float reach = 0.46f;
    float vignetteGone = 1.3f;
    float dim = 0.35f;
    float dimGone = 1.0f;
    float apart = 40.0f;
    float doubleGone = 5.0f;
};

const HitLook& BeingHit();

// How the picture shows the player's health, the same for every weapon: the colour left at 3 bars,
// 2 bars and the last bar, nought to one, the grain and glow at the last two, and the seconds from
// one to the next.
struct HealthLook {
    float colour3 = 0.67f;
    float colour2 = 0.33f;
    float grain2 = 0.04f;
    float glow2 = 0.2f;
    float colour1 = 0.0f;
    float grain1 = 0.12f;
    float glow1 = 0.5f;
    float fade = 1.0f;
};

const HealthLook& HealthPicture();

// How much the gun dips with a crouch or a stand, in times a default size, the same for every weapon.
struct MovingLook {
    float stanceSway = 1.0f;
};

const MovingLook& Moving();

// Takes the values of the weapon now in hand, by its name. Call each time the weapon changes.
void Follow();

// The weapon in hand's values, which the window edits in place.
const Values& InHand();

// Whether the weapon in hand is held in one hand, which neither the sights nor the stance steady
// as they do a gun held in two.
bool OneHanded();

// Whether the weapon in hand is held in the right hand at the side of the view, a pistol or a
// one-handed submachine gun, rather than across its middle.
bool AtTheSide();

// Reads bin\aiming-overhaul.ini over the defaults and writes it back complete.
void Load();

// The Sway setting's value the window's checkbox asked for since the last call: 1 on, 0 off, -1 none.
// For the game thread, which applies it as the setting.
int TakeSwayRequest();

// Whether the game's idle weapon inspection is allowed, which the window switches for the session.
bool IdleInspection();

// The window's contents, for DevTools' overlay.
void DrawWindow(void*);

}
