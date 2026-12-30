---
sidebar_position: 29
---

# Stims and damage

:::info[Verified via reverse engineering]
Code traced in `FarCry2_server`; every address here is the server's. `CStimsEmitterComponent`,
`fRateOfEmission`, `selUsableBy` and `bPlayerOnly` are in GOG `Dunia.dll` too (found as strings; the
functions were not matched). Data read from world 1's `entitylibrary_full.fcb` and the 250 sectors of
`w1_b_2`, decoded with `jackall-cli fcb decode`. Claims marked *(inferred)* were not read in code or
data. Nothing here was seen in game.
:::

Everything that hurts in Far Cry 2 is a stim: a `CEntityEventStims` with a type, a level, a radius
and a falloff. This page covers how a stim finds its receivers, the one component that sends stims on
a timer, and how the player and breakable props turn a stim into damage. It was written for
[a static snake](../design/attacking-animals.md#the-snake), so it stops where that needs it to.

## The stim

`CEntityEventStims` is 0x7C bytes (constructor `0x09447FF0`, vtable `0x0A3B53C8`). The fields that
matter:

| Offset | Field | |
|---|---|---|
| `+0x18` | position | where the stim comes from |
| `+0x24` | sender | the entity that sends it |
| `+0x28` | instigator | who is to blame: the shooter. [`CanDoDamage`](#the-player) reads it |
| `selType`, `nLevel`, `fRadius`, `bFalloff`, `nFalloffMinLevel`, `sDetail` | the data fields | `sDetail` names the kind, such as `explosion` |

Types, in archetype order: 0 None, 1 Bang, 2 Snap, 3 Pierce, 4 Crush, 5 Cut, 6 Health, 7 Burn, 8 Water,
9 Panic, 10 Fear, 11 Morale, 12 Dirt, 13 Reliability, 14 Interest. `DamageHealth` (`0x09446F50`) is
true for 3, 4, 5 and 7.

## How a stim reaches entities

`CEntityEventStims::Send(TEntityHandle ignore)` (`0x09449BA0`), for a stim with a radius:

- **Bang, Snap, Panic, Fear, Morale and Interest** go to `CAIEngine::OnEvent`, as things the AI
  senses.
- **Every other type** asks physics for every entity in the box of ±`fRadius` around the stim's
  position (`GetEntitiesAroundAabb`, collision layer mask `0x7FF`), keeps those whose
  `GetDistanceToEntity` is at most `fRadius`, and calls each one's `OnEvent`. A second pass over
  `CAABBPartitionManager::GetEntitiesInRadius` reaches objects that are not physics entities
  *(inferred: vegetation)*.

The only entity skipped is the `ignore` handle. The no-argument `Send()` (`0x0944B650`, vtable slot
`+0x24`) passes an invalid handle, so it skips nothing, **the sender included**. Where `bFalloff`
lowers the level with distance was not found in `Send`; it is applied on the receiving side
*(inferred)*.

## Stim emitters

`CStimsEmitterComponent` sends its stims over and over, with no brain, script or trigger.

| Field | |
|---|---|
| `bEnable` | whether it runs; saved |
| `fRateOfEmission` | **seconds between pulses**, despite the name; 1 by default |
| `Stims` | the stims, each with its own type, level, radius and falloff |
| `fTimeElapsed` | the running timer; saved |

- **`Update`** (`0x093535A0`): while enabled it adds the frame time to `fTimeElapsed`. Once that is
  more than `fRateOfEmission`, it stamps each stim with its own entity as sender and its own position,
  sends it with the no-argument `Send()`, and resets the timer. It sets no instigator.
- **`OnEvent`** (`0x09353180`): an event named `Enable` sets `bEnable`, one named `Disable` clears it,
  and either resets the timer. `Init` (`0x093536B0`) also registers both names as registered events.
- **It stims its own entity.** Nothing skips the sender, so an emitter on an entity with a physics
  body sends its stims to that body as well.

**Retail use: campfires.** The eight `StimEmitters.Burn.*` archetypes are bare emitters, with
`CStimsEmitterComponent` and `CPersistComponent` level 0. `BurnEmitter` sends Burn level 15 within
1 m with falloff to level 1, once a second, and carries a second, empty stim. 203 sector files place
one. In the campfire at (1,332.2, 3,222.2) in `worldsector4020`, `Lighting.MediumCampFire_0` is a
prefab of seven entities:

- the burn emitter (`BurnEmitter_Small`), placed with `bEnable False`;
- the log pile, `OA_Burnable.Burnable.CampfireLogs`, a breakable prop. Its `OnStateChange` sends the
  emitter `CEntityEvent` `Disable`, switches the light off with `DeactivateLight`, stops the particles
  and plays `0x0044F70A` on the sound point;
- the light-the-fire and put-it-out duty points, whose `STPSpecialActionTriggered` send the emitter
  `Enable` and `Disable`;
- a light, a particle emitter and a sound point.

The emitter sits inside the logs, and the logs' live state has `bBurnStim False` with Pierce and
Crush on, so its own fire cannot break them.

The sound point is an entity with only an empty `CSoundComponent` (`sndptSoundPoint` `FFFFFFFF`) and
a `CEventComponent`. `CSoundComponent::OnEvent` (`0x095821F0`) plays any `CSoundEvent` it receives on
its own entity, so any entity carrying that empty component can be a link's sound target.

## A shot's stims

For each round a gun fires, `CWeaponFireBulletStrategy::SendShotStimsAndEvents` (Steam `0x101138A0`)
sends two sets of stims from the gun's `CWeaponFireBulletProperties`, which the strategy points at
(`+0x50`):

- **`MuzzleStims`**, from the muzzle, with the shooter as sender and instigator, through `Send`
  (vtable `+0x20`). This Bang is how far soldiers hear the shot ([hearing](ai.md#hearing)).
- **`WeaponStims`**, to the weapon itself, through its `OnEvent`.

Each set is an array in the properties of 8-byte entries, the stim's pointer at `+4`: `MuzzleStims` at
`+0x1A4` with its count at `+0x1A8`, `WeaponStims` at `+0x1D4` and `+0x1D8`. The stims are the
archetype's own objects, shared by every gun of it and stamped afresh each shot. `ImpactStims` go out
where the bullet lands, from `SendImpactStims`. **(RE-verified, Steam.)**

**Which gun a bullet's stim came from.** The stim does not name it: its sender and its instigator are
both set from the wielder (decompiled, Steam), and a bullet's `sDetail` is `BulletImpact` for every
gun. The fire strategy holds its `CWeapon` at `+0x40`, a mounted gun its own (RE-verified, Steam), and
the stim is sent and received inside that strategy's `ApplyDelayBullet`, on one stack:

`ApplyDelayBullet` (Steam `0x10115680`) → `SendImpactStims` (`0x10114B40`), which builds the stim on
the stack → the target's `CEntity::OnEvent` (`0x104DDBE0`) → each component's `OnEvent`, a soldier's
counters' being `0x1069D840` → `0x1069C3B0` → [`DamageHealth`](#soldiers).

The bullet is queued before `ApplyDelayBullet`; nothing queues the stim. (RE-verified, Steam; that the
target's virtual `+0x20` is `CEntity::OnEvent` is *(inferred)* from the vtable and the server build.)

**A shotgun is one bullet per pellet.** A gun queues `iBulletsShot` bullets a round (traced in the
server build), and `ApplyDelayBullet` runs for each. The shotguns' `iBulletsShot` is 7: one primary
pellet with `fAngleYawBulletSpread` and `fAnglePitchBulletSpread` 2, and six with the
`fSecondaryAngle…BulletSpread` values, 3 on the Homeland 37, 5 on the USAS-12 and 7 on the SPAS-12
(world 1's entity library). The angles' unit, and whether they are half or full angles, is not
established.

## The player

`CFCXCountersComponentPlayer::HandleDamageStim` (`0x087FDF20`, Steam `0x106A2880`) takes any
`CEntityEventStims`, from a bullet or from an emitter alike, and calls `NotifyAttackerHUD`. Its gate is
`CFCXCountersComponent::CanDoDamage` (`0x087E7250`), which refuses a stim:

- whose instigator is the receiver itself, unless its `sDetail` is an explosion, fire spreading or a
  bullet impact;
- while the receiver is invincible, or dead without having fallen to death;
- that the game rules block as friendly fire;
- of a type the receiver is immune to.

Past the gate the damage is the counters service's curve for the stim's type and level. Then
`ApplyDamageModifierFromStim` (Steam `0x106A0920`, GOG `0x10693010`, `RET 8`) gets the stim and a
pointer to the damage, and sets a machete stim's damage by its own rule. `ApplyDamageMultiplier`
comes last, before `SetHealth`.

`tables.StimEffectTables.PlayerDefault` sends Pierce, Crush, Cut and Burn through one curve,
`Curves.StimEffectCurves.OldDamageHealth`, and Health through `OldRestoreHealth`.
`ObjectDefault`, the table of 1,365 archetypes, uses the same damage curve for the same four types.
The curve's knots:

| Level | 9 | 18 | 24 | 28 | 30 | 32 |
|---|---|---|---|---|---|---|
| Health lost | 47 | 100 | 202 | 399 | 1,000 | 1,604 |

The curve holds its last knot past level 32, so a mission script's `SendPierceStim` at 1,000 or
10,000 takes 1,604. Defence Reversal (`a1sm03`) shoots the player twice that way when he leaves the
church, which kills on every setting.

The player's maximum is a `Curves.PlayerSicknessCurves.HealthMax_*` curve per difficulty. Its first
pair of knots runs from 1,800 to 1,300 on Casual, 1,400 to 1,025 on Experienced, 1,075 to 825 on
Hardcore and 825 to 700 on Infamous. The curve's input is the player's sickness level, 0 to 5, which
`SetSicknessLevel` takes from the game's scripts; the component starts at level 1, which is 1,025 on
Hardcore. In game the player had 495 or 825 on Hardcore and 780 or 1,300 on Casual at different times.

**Hit locations are off for the player.** `ApplyLocationMultiplier` (Steam `0x107645E0`) scales a hit by
the body part only when a flag on the receiver's counters component (`+0x48`) is set, and the player's is
not. In game a head hit on the player did what a torso hit does. The function runs for every receiver,
the player too, and tests the flag itself ([the soldier's damage path](#soldiers)).

**What a stim carries.** A `CEntityEventStims` holds its `sDetail` at `+0x44`, a `CStringID` naming
what dealt it: `BulletImpact` (`0xAB3FB98A`) for every gun's bullet, `0x5BEA92E0` for the machete,
none (`0xFFFFFFFF`) for a mission script's `SendPierceStim`. Its type is at `+0x48` (Pierce 3, Crush 4, Cut 5),
its level at `+0x58`, and the body parts it struck as bits at `+0x5C`: torso `0x003`, head `0x040`,
hands `0x028`, feet `0x500`, arms `0x014`, legs `0x280`. `ApplyLocationMultiplier` tests them in that
order and counts the first that is set. The bits are set on the player's hits too: Difficulty
Overhaul's hit log names the part of each, and Aiming Overhaul tells a head hit by them.

**The last bar is cushioned.** `CFCXCountersComponentPlayerSP::ApplyDamageMultiplier` quarters a hit
while the player's health is below one health bar. In game, below about 120 health a hit that took 42
elsewhere took 13 or 14.

**Healing.** All of it is on `CFCXCountersComponentPlayer`, with its values in `gamemodesconfig.xml`'s
`PlayerSickness/Health`:

- **The bar refills.** `UpdateHealth` (Steam `0x106A0E40`) tops up the bar health is in, a whole bar
  per `HealthRegenRate` seconds (1), once `HealthRegenDelay` seconds (5) have passed since the last
  damage. An empty bar never comes back.
- **The last bar bleeds out.** Below one bar the same function drains a bar every
  `HealthDegenerationLevels` seconds: 15 on every setting. Infamous names `InfamousHealTime`, a curve
  world 1's entity library does not hold.
- **The heal key.** `ProcessHeal` (Steam `0x106A00E0`, `Heal(false, false)` inlined) does the surgery
  below one bar, free, and leaves `CriticalRegenHealthBars` bars: 2, the default, since the
  single-player config does not set it. Above one bar it spends a syrette and fills health to full.
  `CanHealSelf` (Steam `0x106A2CA0`) refuses at full health, and is what allows the surgery with no
  syrette left.
- **Beds and medic cabinets** call `Heal(true, false)` (Steam `0x1069FF70`), which fills health to full
  without a syrette.

### Point-blank damage

`CWeaponFireBulletStrategy::SendImpactStims` adds to the level of a bullet the **player** fires by the
range it lands at. The bands are the weapon's `RangeMultipliers`, one list per difficulty; the AK-47's:

| Difficulty | 0-2 m | 2-5 m | 5-10 m |
|---|---|---|---|
| Casual | +7 | +3 | +2 |
| Experienced | +3 | +2 | +1 |
| Hardcore | +2 | – | – |
| Infamous | – | – | – |

The other primaries and pistols follow the same shape. A soldier's bullet skips the bands: its level is
scaled by `GetAIDamageMultiplier` at the range, after a second roll against
`GetAIPrimaryBulletChanceOfSuccess` at the range. This is **traced in the server build** only.

The level a bullet starts from is its weapon properties' `FireStrategyProperties/Stim_ImpactDamage`
`nLevel`; a shotgun's pellets off the centre of its spread carry their own,
`Stim_ImpactDamageSecondary` (the SPAS-12's 17 and 16). A soldier's level is
`ceil(level × multiplier)`, the multiplier from the curves the properties name under
`CommonProperties/AICurve`, `archDamageMultiplierVisibleCurve` and `...NotVisibleCurve`; with no
name it is 1. Assault rifles name `Curves.AIWeapon.AssaultDamageMultiplier*`, which brought the AK-47's
13 to 10 at 20 m; pistols, SMGs and snipers name none. **Seen in game** (fc2drive): with
the AK's level set to 27 and its curves emptied, a soldier's AK hit the player at 27.

### Range and penetration

**The level is also what the bullet pierces with.** `CWeaponFireBulletStrategy::ApplyDelayBullet`
(server `0x08F5A3E0`) walks the ray's hits in order, up to 5. Each hit gets the level that is left, which
`SendImpactStims` starts from, for the player's bullets and soldiers' alike. After a hit, the level loses the struck
material's `iPiercingResistance`, from `databases/materials/logicmaterials.xml` (100 for a material
that names none), and the bullet stops below 1. Walls, buildings and the ground go by their material
like anything else; only a tree, a physics entity whose `CPhysOwner` kind is 1
(`CPhysOwner::GetOwnerRealtree`, server `0x09AECC90`), leaves nothing. Of hits in a row on one
entity, only the first sends stims.

| `iPiercingResistance` | Materials |
|---|---|
| 1 | bush, grass, high grass, vegetation, straw, stubble, fruit, glass, metal fence |
| 4-7 | tile, burnt metal, leather, soft plastic, roof tile, carpet, flesh and head, electronics, plastic sheet, sheet metal, `Default` |
| 10 | cactus, light wood, light, painted and `res` metal |
| 25-30 | hard wood, soft and hard ground, shallow and deep water, concrete, hard metal, bulletproof glass, `NoImpact` |
| 100 | mud, pebble, sand |

A rifleman behind a bush therefore takes the AK-47's 13 less one, and a second soldier behind the first
takes it less six.

**Not every hit spawns a puff.** For the hits it walks, `ApplyDelayBullet` calls
`CWeaponFireBulletStrategy::SpawnBulletPuff` (Steam `0x1010F3B0`, server `0x08F522A0`), its only
caller, which wraps the shooter's entity proxy in a handle and calls
`CWeaponFireBulletProperties::SpawnBulletPuff` (Steam `0x100FAAB0`, server `0x08F9D850`). The server
build passes that handle by reference; the retail build passes it by value, so the argument there is
the proxy itself (RE-verified, Steam).
`CRandomShooterComponent::SpawnBulletPuff` (server `0x0934C9E0`) calls the latter too, for the ambient
random shooters. No puff comes from a hit on the shooter himself, from a hit on a pawn once the bullet
counts as friendly fire (that hit and every later one), from a second hit in a row on the same pawn's
body, or from a hit whose physics entity is unknown. A tree hit still puffs, then ends the bullet.
Nothing culls puffs by distance from the camera or caps their number. This is **traced in the server
build** only.

**`fRange` is how far the shot reaches.** `ShootBullet` casts its ray `fRange` metres along the shot;
nothing past it is hit. `CTaskShoot::CanShoot`, `CPawnEnemyMonitor::FindEnemy` and
`CTaskCheckQueryRange::DoRun` read it as well.

**`vectorEffectiveRange` and `vectorEffectiveRangeIS` do not touch damage.** Their only reader is
`CFCXPlayerIndicator::IsTargetWithinWeaponRange` (server `0x08DC6E80`), which compares an enemy
player's distance with the far value, from the hip or down the sights, for the multiplayer HUD.
`CWeaponPropertiesCommon::OnLoad` fills a zero pair from `fRange`. The Almost Complete Guide reads
them as the damage drop-off; the only drop-off with range is the player's close-range bands above.
This section is **traced in the server build** only.

## Soldiers

A hit on a soldier goes through `CFCXCountersComponentAI::DamageHealth` (Steam `0x1069C9C0`,
`__thiscall(counters, const CEntityEventStims*)`). It is scaled by the body part with
`DefaultCountersService/HitLocations`: head 6, torso 1, arms 1, legs, hands and feet 0.5.

**Which characters share it.** It is the function of `CFCXCountersComponentAI`, the counters of the
AI's people; which archetypes besides the soldiers' carry that component was not listed.
`CFCXCountersComponentAIBuddy` overrides the function and, unless it goes
to the buddy's own down-by-death, calls the soldiers'. Animals have
`CFCXCountersComponentAnimal::DamageHealth` (server `0x08B1F7F0`), and the player his own components.
(RE-verified, Steam: the vtable and call references.)

**The path of a hit**, in order (RE-verified, Steam, except where marked):

1. While a health failure is in progress (`+0x84` set), the call returns with no damage.
2. The counters service's `GetStimEffect` (vtable `+0x4C`, Steam `0x107670F0`) gives the damage from
   the stim's type and level; no damage ends the call. It sends a negative curve value through
   `ApplyLocationMultiplier`. A stim whose severity (`+0x4C`) is not −1 takes a table value instead
   and skips the location; bullets take the curve *(inferred: the constructor sets −1, and world 1's
   library names no severity)*.
3. The instigator's equipped weapon adds its `Damage` bonus. The bonus function returns
   `x × multiplier + add + x` (decompiled), so it can carry a flat term; whether any weapon has one is
   not known.
4. The result comes off the current health. The hit then goes to `HandleRegularWeaponDamage`
   (`0x1069C7D0`) or, with a [weapon severity](#soldiers) above 0 on the player's hit,
   `HandleHealthFailureWeaponDamage` (`0x1069BDA0`) (the severity test is decompiled, the names are
   the server build's).
5. The new health is written to the health counter.

`ApplyLocationMultiplier` (Steam `0x107645E0`) is
`__thiscall(service, receiver's entity proxy by value, const CEntityEventStims*, float damage)`,
returns the damage in `ST0` and ends in `RET 0xC`; it releases the proxy. `GetStimEffect` is its only
caller, and calls it for every receiver with a negative curve value. It returns the damage unchanged
when the receiver's counters flag (`+0x48`) is unset or the stim names no body part.

**His health is his army's, not his own.** `CFCXCountersComponentAI::ApplyArmyPillar` (server
`0x087EDED0`) sets his health and his weapon's reliability from a value kept per army, blue or red,
unless his archetype's `fAgentHealth` is 0 or more. The values come from `CounterHealthRatingsTable`
and `CounterReliabilityRatingsTable`, rated high, medium, low and failure per act:

| Act | Health high / medium / low / failure | Reliability high / medium / low / failure |
|---|---|---|
| 1 | 250 / 150 / 130 / 50 | 240 / 120 / 80 / 20 |
| 2 | 250 / 130 / 100 / 50 | 180 / 130 / 100 / 20 |
| 3 | 250 / 160 / 120 / 50 | 220 / 160 / 120 / 20 |

In game every merc had 250, the high rating; which rating each army holds was not traced.

**Going down.** A hit that takes him under the failure value (50) downs him instead of killing him
only if `CanHealthFailureOccur` (server `0x087EE270`, Steam `0x1069B8D0`, `RET 8`) allows it; otherwise
the hit kills him outright, whatever health it would have left. The body part plays no part in the
decision, though the stim it is given carries it:

- never in a vehicle;
- always for a machete hit;
- otherwise only for a hit by the player, while fewer soldiers of both armies are down than the
  player's reputation level allows, on a roll against that level's chance times the weapon's
  modifier.

The levels are `Infamy/Levels` in `gamemodesconfig.xml`. Since reputation rises with the story, more
soldiers go down as it goes on:

| Reputation | Chance | Down at once |
|---|---|---|
| 0-15 | 15 % | 2 |
| 16-35 | 25 % | 3 |
| 36-65 | 35 % | 5 |
| 66-95 | 50 % | 8 |
| 96-130 | 65 % | 11 |
| 131+ | 80 % | 14 |

The cap is `CFCXCountersService::GetMaxNPCsInFailure` (Steam `0x107645C0`). This is **traced in the
server build** and matched in `Dunia.dll`.

A weapon can override that rule for the player's hits. Its `selHitLocation_Torso_Severity` and
`selHitLocation_Limb_Severity` (0 normal damage, 1-3 health failure levels, 4 kill) pick the hit's
path in `DamageHealth`. At 0 the rule above applies, and it has no cap on overkill: a hit far past his
health still downs him at 49. At 1-3 the same decision runs on every hit, so a hit that would not have
taken him under 50 can down him too, and a refused one deals its damage or kills as before. At 4, and
on any head hit, he dies. In world 1's library:

| Weapon | Torso | Limbs |
|---|---|---|
| AS50 | 4 | 3 |
| Dragunov | 3 | 2 |
| Desert Eagle | 2 | 1 |
| Dart Rifle, LPO-50 | 4 | 4 |
| M1903 | 1 | 0 |

Every other weapon leaves both at 0.

A downed soldier runs `CBrainMercThresholdHealthVictim`: he calls for help, limps to cover, waits to be
carried or healed by a comrade, and while the target is visible and close enough aims at it and
shoots (`RepelTarget`). Which weapon he shoots with there was not checked. In the range a comrade
lifted a downed soldier onto his shoulders, carried him a moment and dropped him on the ground.

A downed soldier keeps the health the hit left him, but never more than 49, and 49 when the hit would have killed him: a rifle hit from 109 downed one at 4, one from 51 at 49 (fc2drive, GOG). For 0.4 s after that,
hits do nothing (`fHealthFailureCantDieDuration`). After that, torso hits do half their damage and limb
hits a fifth: `fHealthFailureTorsoHitModifier` 0.5 and `fHealthFailureLimbsHitModifier` 0.2 on
`CFCXCountersComponentAI`, in all 135 soldier archetypes. Each soldier's component holds its own copy, at
`+0x90` and `+0x94` in `Dunia.dll` (`+0x7C` and `+0x80` in the server build), and
`HandleRegularWeaponDamage` reads it on every hit (**traced in the server build**, the offsets matched in
Steam's `Dunia.dll`). With the limb share set to 0.13 on a downed soldier, a leg hit on him took 14 of an AK-47's 105
(fc2drive, GOG).

**A fall he is sure he will not survive.** When a soldier starts to fall, `CPawn::SPawnImpl::UpdateJump`
(server `0x08FCC600`) casts a ray 10.1 m down from him, 2.1 m for the player. If it finds no ground
it sends him `falltodeath_ai`, and `CFCXCountersComponentAI::OnEvent` sets a flag (`+0x94`) that makes
his next landing a Crush stim of level 1000 with no instigator, whatever the speed:
`ApplyLandingDamage` (`0x087E62D0`) takes it as forced, where otherwise `GetStimLevelFromFall`
(`0x09403690`) rates the landing by its speed. **RE-verified in the server build.**

A soldier spawned far from the player can meet it on flat ground. On the test range a rifleman
spawned 56 to 130 m away now and then took that stim 1.4 to 1.9 s after the spawn, his health 250 to
0, and lay dead where he stood, a drop of 0.5 m or none. A second one spawned at the same spot within
about half a minute lived; the next one after that could die again. Read as: the ground under a
far spot can be missing from the physics world for a moment, so he falls and the ray finds nothing.
What streams that ground in was not traced (fc2drive and a hook on `DamageHealth`).

Soldiers the range places as entities meet the same death when their sector loads with the player
far away, most of four at once. A placed object with collision under each of them ends it: with a
`WallBarrier01_BK.Multi` buried to floor level beneath every guard, 24 of 24 spawns lived (fc2drive,
GOG).

## Breakable props

A `CCompoundPhysComponent` object is a state machine over named parts. 683 of world 1's 954 compound
archetypes have two states. Each state node carries:

- `fHealth`;
- a `Stim` block, `bPierceStim`, `bCrushStim` and `bBurnStim`, saying which types hurt it. There is no
  flag for Cut;
- `OnDamage` and `OnEvent` transitions, `selNextState`: 0 Destroy, 1 Stay, 2 Next, 3 Specify;
- optionally an `Explosion` with its own stims, sent on entering the state.

The node's mesh parts and `.hkx` bodies share the state's names (`StatePrim01` whole, `StatePrim02`
and `03` the broken pieces, `HIGH_StatePrim01` the detailed collision), and the archetype's
`hidDescriptor` bakes the `.xbg` object indices, bounding boxes and state-to-body map.

**Damage.** `CCompoundPhysComponent::DamageParts` (`0x09524CD0`) returns at once when
`Damage.bPlayerOnly` is set and the stim's instigator is not the local player. Otherwise the node's
`ApplyDamage` (single body `0x0954A290`) asks the counters service how much the stim takes, and the
stim's own virtual, handed the node's `Stim` flags, decides whether it counts. That virtual was not
followed, so whether a Cut stim leaves a node alone is *(inferred from the flag set)*.

A bullet takes off what `OldDamageHealth` gives for its impact level, about 5.2 a level up to 9 and
5.9 a level above. The red explosive barrel (`Explosives.ExplosiveBarrel_NEW`) has `fHealth` 350 in
its whole state and `bExplodes` on its next, and the outposts' ammo pickups (`Ammo.Small_*_Pickup`)
have 100. Single shots, counted in game: the AK-47 (level 13) set a barrel off with the 6th hit, the
VSS Vintorez at level 7 with the 10th and an ammo pickup with the 3rd *(seen in game, GOG v1.03)*.
The barrel's `CIgnitorComponent` (`bIgniteOnPierce`) did not set it alight on a hit from either gun.

**Events.** `BroadcastEvent` (`0x09523790`) raises:

| Id | Name | Delivered |
|---|---|---|
| 0 | `OnStateChange` | to the entity's own `OnEvent` |
| 1 | `OnPartBreakOff` | to the event links (`CEventComponent::BroadcastEvent`) |
| 2 | `OnDamageLastState` | to the event links |
| 3 | `OnEventLastState` | to the event links |
| 4 | `OnEventDamageStateChange` | to the entity, its bound children and the event links |
| 5 | `OnDestroy` | to the entity's own `OnEvent` |
| 6 | `OnDamage` | to the event links |
| 7 | `OnPostStateChange` | to the entity's own `OnEvent` |

`OnStateChange` still reaches links: retail campfires and street lights link on it. A street bulb in
`worldsector3860` (`Lights.LightsStreetColonial01_Bulb_34`) sends its time-of-day trigger
`CTriggerEnableEvent` `SetDisabled` with `bEnable False` when it is shot out.

## Scripts

The Lua global `SendPierceStimWithOrigin(target, origin, level)` (`0x086DC880`) builds a bullet hit,
a `CPhysBulletHitStim` of type Pierce at the given level, placed at the target's position with
`origin` as the shooter. It hands it straight to the target's `OnEvent`, with no radius, and then
sends the target a `CPawnEventFakeBullet`. The Domino node `SendPierceStim` calls it, or
`SendPierceStimNoOrigin` without an origin, with level 15 when none is given.

## Mines

The IED mine (`weapons.Explosives.IED_Base.IED_Mine`) is a `CExplosive` with no trigger. It explodes
on a Burn stim (`StimsToExplode`) or from the detonator, then sends Crush 29 within 15 m, Bang 10
within 150 m and two short-range Burns. No retail sector places one. So the mine deals no damage by
proximity; of what was read, the stim emitters are what hurts whoever stands in a spot. Fire regions
(`CFireRegionComponent`) were not read.

## Unknowns

- Whether an emitter's stim reaches the player. The physics query should include the player's
  character body *(inferred)*.
- What `NotifyAttackerHUD` shows for a stim with no instigator.
- Where falloff is applied, and whether `GetDistanceToEntity` measures to the entity's position or its
  bounds.
- Whether a compound node ignores Cut.
