// Damage stims and the counters components they hit: the fields and handlers every damage feature
// reads.
#pragma once

#include "fcse_api.h"

#include <cstdint>

namespace CombatOverhaul::Damage {

// CEntityEventStims::selType of the stims a weapon deals, its muzzle's Bang among them.
enum StimType { kBang = 1, kPierce = 3 };

// The body part a stim hit.
enum BodyPart { kHead, kTorso, kArms, kLegs, kHands, kFeet, kNoBodyPart };

// __thiscall with one stack argument, which a free function spells __fastcall.
using StimHandlerFn = void(__fastcall*)(void* counters, void* unused, const uint8_t* stim);

// CFCXCountersComponentAI::DamageHealth.
extern FCSE::Relocation<StimHandlerFn> SoldierDamage;

int Type(const uint8_t* stim);
BodyPart Part(const uint8_t* stim);

// Whether a gun's bullet dealt the stim: its sDetail is BulletImpact. A mission script's stim has none.
bool FromGun(const uint8_t* stim);

// Whether the local player caused the stim, and whether the player sent it: a near miss names
// the shooter only as its sender.
bool ByPlayer(const uint8_t* stim);
bool SentByPlayer(const uint8_t* stim);

// A CFCXCountersComponent's current health, or NaN.
float Health(const void* counters);

}
