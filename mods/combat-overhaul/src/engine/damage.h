// Damage stims: the fields every damage feature reads.
#pragma once

#include <cstdint>

namespace CombatOverhaul::Damage {

// CEntityEventStims::selType of the stims a weapon deals, its muzzle's Bang among them.
enum StimType { kBang = 1 };

// The body part a stim hit.
enum BodyPart { kHead, kTorso, kArms, kLegs, kHands, kFeet, kNoBodyPart };

int Type(const uint8_t* stim);
BodyPart Part(const uint8_t* stim);

// Whether a gun's bullet dealt the stim: its sDetail is BulletImpact. A mission script's stim has none.
bool FromGun(const uint8_t* stim);

// Whether the local player caused the stim, and whether the player sent it: a near miss names
// the shooter only as its sender.
bool ByPlayer(const uint8_t* stim);
bool SentByPlayer(const uint8_t* stim);

}
