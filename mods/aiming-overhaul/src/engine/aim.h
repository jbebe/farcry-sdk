// The player's aim, as the first-person camera sees it once a frame, and the eye's place off the gun.
#pragma once

#include <cstdint>

namespace AimingOverhaul::Aim {

// Metres along the view's own axes.
struct Offset {
    float right;
    float up;
};

struct Shift {
    float right;
    float up;
    float ahead;
};

// Radians a second the look turns, right and up.
struct Turning {
    float right;
    float up;
};

// What the plugin adds to the camera this frame.
struct Adjust {
    // The hand's drift, which the eye follows down the iron sights.
    Offset drift;
    // The view's roll, in radians, right positive: with the body as it leans, and with the shots.
    float roll;
    // The view's pitch as the shots and hits kick it, in radians, up positive.
    float pitch;
    // How far the eye moves, as a hit punches it back.
    Shift eye;
    // How much wider the field of view is, as a share, as full-auto rounds kick it.
    float wider;
};

// Once a frame, with the player's pawn and the seconds since the last, before the camera is placed
// from the body, so what turns the body this frame turns the view too.
using FrameFn = Adjust (*)(uint8_t* pawn, float seconds);

// Follows the weapon in hand, or null: true when the engine never shows its scope's sight picture,
// having no scope part to show, so that it is up once the sights are raised.
using FollowWeaponFn = bool (*)(uint8_t* weapon);

// Once a frame, as the camera has been placed: where the eye is and the unit vector it looks along,
// in the world.
using PlacedFn = void (*)(const float eye[3], const float forward[3]);

// Hooks the first-person camera; `frame` and `followWeapon` then run once a frame, and `placed`
// after it. False, and logged, when the camera cannot be hooked.
bool Install(FrameFn frame, FollowWeaponFn followWeapon, PlacedFn placed);

// How far the eye has settled into the iron sights, and into a scope's own sight picture, eased
// from nought to one. At most one of them is above nought.
float Settled();
float Scoped();

// Whether a scope's own sight picture is up in the game's frame, which the engine shows at once
// and the render thread can draw a frame or more later.
bool ScopeUp();

// Whether the weapon has a scope's sight picture to show, as the engine's flag for it says.
bool HasScope(uint8_t* weapon);

// The player's pawn as the camera last followed it, or null; safe from any thread, to compare only.
uint8_t* PlayerPawn();

// The camera's field of view this frame, in radians, as the engine projects it: the horizontal
// angle of the default widescreen mode.
float Fov();

// Whether the player is down the iron sights or a scope at all.
bool Aiming();

// Game thread, as the world unloads: the weapon in hand and the look are followed afresh, whatever
// comes at their addresses.
void Forget();

// How fast the look turned over the last frame, unsmoothed; nought across a cut. On the game thread.
Turning Turned();

// How many times the scope last raised magnifies the view.
float Magnification();

// The name of the weapon in hand's entity, empty when there is none, and how many times the weapon
// in hand has changed, which says when to read the name again.
const char* WeaponName();
uint32_t WeaponChanges();

// Where the eye was last placed, in the world, or null before it was.
const float* Eye();

// The first-person camera entity's binding to the body's view bone, or null; on the game thread.
uint8_t* CameraBinding();

// The binding of the weapon in hand's entity to the bone it hangs from, or null; on the game thread.
uint8_t* WeaponBinding(uint8_t* weapon);

// The view's direction, as a unit vector in the world: the body's look this frame.
void Forward(float out[3]);

// The unit direction the camera was last placed looking, in the world: the view as the engine shoots
// along it, the look's sway and shake included.
void CameraForward(float out[3]);

// Whether a scope's magnification comes in at once with its sight picture rather than easing in
// over the raise, so the view outside the lens keeps the field of view it eased to.
void SetZoomAtOnce(bool atOnce);

// The vertical scale every gun is aimed at, down its sights and around a scope's lens: the hip view's
// scale, from the screen's constant and the camera's unaimed angle, times the aim zoom.
float AimScaleY();

// How far the sights are raised, nought to one, as far as the view has eased to the aim's field of
// view; from any thread.
float Raised();

// Whether the view eases to the aim's field of view down a gun's iron sights; off, it keeps the field
// of view unaimed. A scope always eases to it.
void SetIronsightZoom(bool enabled);

}
