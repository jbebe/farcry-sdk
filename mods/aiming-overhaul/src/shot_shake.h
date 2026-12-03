// The view shaken by the player's shots, as hard as the round pushes: a kick up that springs back,
// which through a burst of full-auto fire fades into a roll clockwise and back, each round of it
// widening the field of view for a moment. A single shot widens it too and knocks the gun back,
// and every shot kicks a scope's eyepiece. The shot keeps its line.
#pragma once

#include "body.h"
#include "engine/kick.h"

#include <cstdint>

namespace AimingOverhaul::ShotShake {

// The view's turn off the look, in radians, pitched up and rolled right, and how much wider its
// field of view is, as a share.
struct Turn {
    float pitch;
    float roll;
    float wider;
};

// Reads whether the weapon now in hand, or null, fires full auto, and drops the last gun's knock.
// Call each time the weapon changes.
void FollowWeapon(uint8_t* weapon);

// Drops the last shot's knock, where the gun leaves the hands or the player their feet.
void Drop();

// Shakes the view for a shot: by its round's push, or where the gun names no round, by the game's
// kick for the gun, its wear and the sights.
void Kick(const Kick::Kick& kick);

// Once a frame, with the seconds since the last: the view's turn this frame, none while a scope's
// sight picture is up.
Turn Update(float seconds);

// How far a single shot knocks the gun back this frame.
Body::Offset Posed();

// How far a scope's eyepiece has kicked back toward the eye from the last shot: one at its most
// for most guns, more for a gun with a hard kickback of its own. Read on any thread.
float ScopeKick();

// What the window shows under its sliders: the weapon in hand's round and what its last shot shook.
void DrawLastShot();

void SetEnabled(bool enabled);

}
