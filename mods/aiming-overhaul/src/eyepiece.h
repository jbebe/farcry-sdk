// A magnifying scope seen as in life: the gun stays drawn at the aim's field of view, and the game's own
// zoomed view shows only inside the scope's ocular, through its glass, under its reticle, the eye
// settled behind the lens.
#pragma once

#include "engine/frame.h"
#include "scopes.h"

#include <d3d9.h>

#include <optional>

namespace AimingOverhaul::Eyepiece {

// The lens on screen: its centre off the screen's, x right and y down, and its radius, in screen
// heights. Then how far the eye is off the scope's axis, right and up, and behind the exit pupil's
// plane, the exit pupil's radius and the tangent of the angle a lens radius is seen at, in metres
// and tangents, and what the world camera's scale is multiplied by to draw as the gun is drawn, at
// the aim's field of view. The lens shows at its centre the zoomed world at `picture`, off the
// screen's centre in screen heights: where the scope points.
struct Opening {
    float x;
    float y;
    float radius;
    float eyeRight;
    float eyeUp;
    float eyeBehind;
    float exitPupil;
    float tanPerRadius;
    float widen;
    float pictureX = 0.0f;
    float pictureY = 0.0f;
    bool free = false;
};

// An illuminated reticle's light: how much it spreads around its strokes, and how far their insides
// burn toward a hotter shade of their colour.
inline constexpr float kHalo = 0.35f;
inline constexpr float kHeat = 1.0f;

// The scope's reticle as a texture, made the first time it is asked for after another's; null while
// the device or the file refuses it.
IDirect3DTexture9* ReticleFor(IDirect3DDevice9* device, const Scopes::Scope& scope);

// Whether the weapon in hand has a lens drawn this way, on and carried; and whether the engine's
// swap to its sight picture is kept from `weapon`.
bool LensCarried();
bool KeepsSwap(const uint8_t* weapon);

// Game thread: how far a scope held to the eye is up, nought to one, which holds the gun still in the
// arms but for its own sway; nought for a scope the gun moves freely.
float Held();
// The same, from the game's raise of it on: how far the arms have taken it to where it is held.
float Holding();

// Game thread: where a shot fired down the lens scope in hand starts, the eye's point on the scope's axis,
// from the gun root's world matrix `root`; the shot goes along the root's +y, the axis the picture is
// centred on. False with no lens scope or no eye placed.
bool SightPoint(const float root[16], float origin[3]);

// Game thread: how far the gun's axis points above and to the left of the view as last placed,
// radians.
void AxisOffView(float& pitch, float& yaw);

// Game thread: whether the lens scope in hand is one the gun moves freely, which points along the
// gun's axis; a scope held to the eye points along the view but for its own lag.
bool FreeScope();

// Game thread: whether a lens scope's picture is up, so its shots leave along the barrel, where it
// points.
bool BarrelUp();

// Game thread, once the camera is placed: finds the lens on the gun, and settles the eye behind it.
void OnCameraPlaced(const float eye[3], const float forward[3]);

// Game thread: the gun in hand or its sight changed, so the eye's learned place is put back on it.
void Refollow();

// As the gun's colour pass begins: measures the lens and copies the zoomed world it shows, before
// anything is laid over it.
void BeforeColour(IDirect3DDevice9* device);

// Render thread, as the gun's depth pass begins: works out how far the gun is moved this frame, for
// its depth and colour draws alike.
void BeforeDepth();

// As the gun's colour pass ends: the lens measured from the gun as drawn, and its picture through its
// glass over the gun's own lens.
void OnGunPass(const Frame::Pass& pass);

// Whether the lens opens this frame, its zoomed world copied; known as the gun's colour pass begins.
bool Opened();

// The reticle over the finished frame.
void OnComposite(IDirect3DDevice9* device, IDirect3DSurface9* frame);

// The same, added after the frame's other composites: runs only where the gun's draws did not bring
// the first.
void OnLateComposite(IDirect3DDevice9* device, IDirect3DSurface9* frame);

// The lens this frame, once measured.
std::optional<Opening> Open();

// The lens as this frame will open it, from the game thread's placement nearest the last frame's
// camera, which is all there is before the world is drawn; none where there is no placement.
std::optional<Opening> Planned();

// The scope's ocular this frame: the lens once it is open, and while the scope is still being raised
// to the eye, the ocular as the gun is drawn, which shows nothing but the dark tube.
std::optional<Opening> Ocular();

// Moves `pixel`, where the zoomed world draws a point, to where `lens` shows it; false where the lens
// does not show it.
bool ThroughLens(const Opening& lens, float pixel[2]);

void SetEnabled(bool enabled);

void ReleaseDeviceObjects();

}
