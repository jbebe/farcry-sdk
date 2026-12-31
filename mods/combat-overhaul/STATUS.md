# Combat Overhaul

Purpose: Realistic, lethal combat with the player both ways: damage, his healing, and whether and how well soldiers see, fire at and fight him as a squad.
Stage: active

## Features

- [done] Real rounds: each gun's damage from its real cartridge, no AI damage curves, no close-range bonus - range-checked
- [done] Cartridge entity data (bullet mass, muzzle velocity, energy) for other mods - read by Aiming Overhaul's shot shake
- [done] Hit locations on soldiers: a head hit kills, torso 0.165, arms and hands 0.105, legs and feet 0.3, four AK-47 hits to the body as if under a soft vest; the player takes hits whole - range-checked; card passed, user 2026-12-02: "let's assume the cards are tested and the mod works"
- [scrapped] Blood by muzzle energy, only where the round goes in, a dark red mist with droplets - taken out, user 2026-12-30: "blood goes completely"
- [scrapped] Blood spatter behind a body hit and a puddle under the dead - taken out, user 2026-12-30: "blood goes completely"
- [done] Health by difficulty in AK-47 hits from full: Easy 37, Normal 14, Hardcore 3, Infamous 1, from the game's own health and a gun hit on the player scaled, 0.2 on Easy, 0.44 on Normal, whole on Hardcore, 2.5 times on Infamous; falls, fire, explosions and a mission's scripted blows as in the game - Normal retuned from Nexus feedback, user 2026-12-17: "37 14 3 1"; Hardcore range-checked; Easy fc2drive-checked 2026-12-02, an AK-47 hit took 70 and a script's level-15 pierce the game's 82; user 2026-12-02: "keep the health pools the original and the damage difficulty curve different, so that less part of the mod conflicts with the base game logic"
- [scrapped] Damage options in the Mod Configuration menu (sliders, switches, profiles), asked for on Nexus - user 2026-12-17: "we dont have a difficult setting for damage. easy-normal-hc-inf thats all we have"
- [scrapped] Soldiers' aim lowered, asked for on Nexus - user 2026-12-17: "leave it as is"
- [scrapped] Fewer syringes on Normal, a player's request after 0.2.0 - user 2026-12-17: the game's caps stay, the mod changes only damage
- [scrapped] Hardcore at Normal's damage, a player's request after 0.2.0 - user 2026-12-17: Hardcore keeps the 3rd hit
- [scrapped] Arm or torso hits downing a soldier again, so he can be finished off, a player's request after 0.2.0 - user 2026-12-17: only a leg hit downs him
- [done] Last-bar cushion on Easy and Normal only - range-checked on Hardcore; on Easy an AK-47 hit on the last bar took 17-18, fc2drive 2026-12-02
- [done] Healing: the game's own bar refill, none on Infamous - range-checked on Hardcore
- [done] Going down: a leg or foot hit that would kill a soldier downs him instead, then limb hits on him do 0.11; the machete like any other hit, the game's knockdown on it dropped - range: "good like this" with arms downing too; legs only range-checked, unplayed; the machete the user's pick (2026-12-01)
- [done] Hit model: aim settles with range, real chance capped at 0.85, recoil, crossing, 15 % head aim - "good like this"
- [done] Hunting soldiers settle in 0.3 s and can hit with the first shot, only if alert 2 s before sighting - range-checked
- [done] No headshot on first contact: no head aim in a soldier's first 3 s on the player - fc2drive's combat logs 2026-12-01: 115 shots in a soldier's first 3 s, none at the head; 12 of 66 after
- [done] Fire discipline: hold fire until he recognises the player, at a glimpse in a fight - "It works! I never felt like this in a game"
- [done] Range falloff: pistols and SMGs lose accuracy with range, a shotgun deadly to 20 m - card passed, user 2026-12-02
- [done] Intuition 1 s in place of 6 s - range: "they lost my real position"
- [done] Suppression: a near miss shakes his aim for 1 s, a hit panics him into firing back - range passes
- [done] Squad memory: hunted while within 15 m of the last sighting - holding never shown on the range, accepted
- [done] Watched spot: a re-peek from the same spot meets a settled rifle - "they expect me to peek from the same spot"
- [done] Perception: notice and recognise distances by stance, movement, side, behind, night - the user's model; walk-ins all match
- [done] Fighting soldiers see 1.5 times as far, alerted 1.25 - user: "It feels realistic"
- [done] Grass: crouched in grass halves the distances; tall grass on a crest hides - "I dont see them but they dont see me either"
- [done] Bushes hide the player wherever their leaves are - fc2drive-checked
- [done] Shade by day halves recognition; a lamp at night extends it 1.25 times - fc2drive-checked
- [done] The player's flashlight, Flashlight's rules read from its beam channel: lit lifts night, in the beam all around, 60 m in the dark - fc2drive-checked at night; card passed, user 2026-12-02
- [done] Fog limits sight, a sandstorm's to 40 m - range-checked
- [done] A soldier at the wheel sees only through a 50 degree windscreen - card passed, user 2026-12-02
- [done] Camo suit hides a still player in grass beyond 3 m from a soldier not fighting him - fc2drive-checked
- [done] Notice delay only at his side, at most 2 s; in his focus at once - card passed, user 2026-12-02
- [done] Shots give the player away to soldiers already alert, within the gun's report - range-checked
- [done] Launchers fired at the player only in a vehicle; on foot he draws his other gun - card passed, user 2026-12-02
- [done] Squad roles: half assault, half suppress, every squad, one fighting only a buddy too - range-checked; every squad the user's pick (2026-12-01)
- [done] Assaulters fire from cover; flanks 20/15 m wide; the game's height attack and relocating switched on - range-checked
- [done] Cover by where the player is: crouch and fire at him in the open beyond a 20 m run to cover, cover first when he is behind cover, searches 30 m, else the flank below - range-checked at 10 m and 20 m; card passed, user 2026-12-02
- [done] Stand-down: an alert ends after 90 s, the soldier walks back to where he was - card passed, user 2026-12-02
- [done] Short exposures from cover: up 1.5 s at a time, the pop-up twice in 9 s, then another spot preferred - card passed, user 2026-12-02
- [done] Duck at the crack: a round past a soldier at cover in a fight with the player drops him 1.5-2.5 s, then he moves on - card passed, user 2026-12-02
- [done] Flank a player behind cover: a soldier with no cover in reach runs out 20/15 m to his side, a random side, then comes in by the game's rush, standing, in place of the straight rush - range-checked: two of three came in from 38-40 m to 8-13 m, the third kept flanking at 40 m; card passed, user 2026-12-02
- [done] Grenades in a fight: every soldier carries one grenade, none more, spent by any throw; one throws at where he last saw a player kept behind cover 3 s, 8-30 m off, lobbed at 45°, else 65° or 30° where blocked, 10 s between throws - the game's own fight throw, never triggered as shipped - range-checked: throws at 20-30 m spent the grenade, the others ran from it; recorded at the long wall, the grenade over the player's wall; played: "I cant stay at one place because I'm smoked out with grenades ... This is perfect."
- [scrapped] Dead soldiers drop a grenade only if they still carry it, no roll - "dropped grenades should work like the base game, the thrown grenades do not affect it"
- [scrapped] A soldier at the wheel seeing you through his side window up close - user 2026-12-02: "let's scrap it and keep it as is"
- [postponed] Alerted by a kill: onlookers crouch before drawing - the game already sends them to cover or away 0.2 s after an unseen kill, standing 0.35 s to draw (fc2drive); after 0.1.0, user 2026-12-02
- [scrapped] Combat log per session in bin\combat-overhaul-logs, and its hit lines - moved to DevTools
- [done] Perception and brain traces for testing (-perceptiontrace, -braintrace)
- [done] Combat lines sent on FCSE's combat channel for DevTools' combat log, and nothing written when nobody hears - DevTools' log seen in game, GOG 2026-11-11
- [postponed] Traces removed once tests read soldiers' sight and brain tasks through DevTools' remote control - plugins hold no test logic; after 0.1.0, user 2026-12-02
- [done] Difficulty spread (item G): the damage the player takes and the cushion follow the setting, the mod's own rules are the same on every setting - user 2026-12-02: "no, same for all difficulties"
- [postponed] Range falloff as data: each pistol, SMG and shotgun names its own archTargetDistanceCurve (the library's 14 unused per-weapon curves, knots rewritten), in place of the GetTargetDistanceFactor hook; the curve also reaches fights between soldiers - cheaper-route sweep 2026-12-09, code path verified; after 0.2.0, user 2026-12-17
- [postponed] No refill on Infamous as data: the Infamous DifficultyLevel in PlayerSickness/Health points RegenRate at a new one-knot curve of 0, in place of the UpdateHealth hook - cheaper-route sweep 2026-12-09, likely; after 0.2.0, user 2026-12-17
- [on hold] How enemies differ (item C): skill by role, guard posts below patrols below bodyguards - "don't implement, just discuss"
- [on hold] Blood drips from a wounded player - paused by the user
- [done] All of the mod's blood taken out, the game's own back: the mist by muzzle energy, the spatter behind a hit and the puddle under the dead, with the impact records, decals and particle effects the layer shipped for them - user 2026-12-30: "blood goes completely"; a body hit shows blood again, which the players whose rifle hits showed none asked for
- [done] The player's hits by gun: how special a gun is (rarity, price, ammo count) weighed against its real round, balance winning (the user's rule, 2026-12-30). Body hits that drop a soldier: Eagle .50 3, FAL 3, PKM 3, AR-16 4, M249 carried and mounted 4, M1903 2, Dragunov 2; the G3-KA4 and AK-47 stay at 4, the mounted M2 at 2, pistols and SMGs at 7 to 11, and the AS50 at 1, which the game's own torso severity for it already gave; the Homeland 37, SPAS-12 and USAS-12 need 10 pellets of the 7 a shell fires, the DLC shotguns 11, so one shell to the chest never kills. Only the player's hits on soldiers, civilians and buddies; an enemy's gun on the player and soldiers on each other keep the real round's (user 2026-12-30, "1. a"). Players' reports 2026-12-09 to 12-25; reverses the 2026-12-17 scrap of fewer torso hits for sniper rifles - fc2drive on the range, GOG, 2026-12-30: all 19 hand guns at their counts, a shotgun's first shell never dropping him at 2, 5 and 10 m, a rifleman's hit on the player still 349
- [new] With Realism Plus or its Redux: the gun copies its patch override library adds (the bought FAL, Dragunov, MP5, SPAS-12 and Desert Eagle among them) carry none of this mod's entity data, so they hit by the round alone and give Aiming Overhaul no cartridge - read from its files 2026-12-30, not tried
- [postponed] Talking guards' sight (perception phase 2) - user: don't touch social posts
- [scrapped] Shots through thin cover: huts, doors, fences and awnings re-tagged thin - user 2026-12-02: "the drop and the wallbang is scrapped"
- [scrapped] Bullet drop on the player's shots - user 2026-12-02: "the drop and the wallbang is scrapped"
- [scrapped] A vest - "Scrap it. We don't need it."
- [scrapped] Regeneration - "regen totally renders useless the syringes"
- [scrapped] Three healing states (surgery, syrette, slow climb to full) - "not well thought out", the game's health restored
- [scrapped] Reaction hold on first contact - "so they react fast on the first notice"
- [scrapped] The last man falls back (item B) - "doesn't fit the game"
- [scrapped] Shotgunners pushing inside 12 m, and the 3 m stop - the game already pushes from 50 m to 12 m
- [scrapped] Blood from full-auto fire on the body - "full auto in itself should not make a mist"
- [scrapped] Blood cone where a round comes out - "lets do only the front"
- [scrapped] Rescue fix for assaulters firing from cover - "I dont need rescue fix"
- [scrapped] Suppressive fire at the spot the player ducked out of sight - not wanted
- [scrapped] Headlights giving the player away - soldiers hear the car
- [scrapped] Damage falloff with range on the player's hits (item E) - not needed within 150 m
- [scrapped] Vertical sight limit (K) and a heard step meaning investigate (L) - covered by the round cone and J
- [scrapped] Recognition: an alerted soldier keeps looking - never acted, removed
- [scrapped] A squadmate killed in view crouches him where the game stands him up to stare - the game's plan almost never runs (fc2drive)
- [scrapped] Re-settle after a reload, close-range recoil scaling, over-cover fade-in - decided against 2026-10-26

## To validate

- range a rifleman at 10 m, any rifle: the game's own blood on a hit, and no dark mist, spatter behind him or puddle under the dead - fc2drive pictures only
- range a rifleman, the FAL, Dragunov and a shotgun: 3 body hits, 2 body hits, and never one shell to the chest - fc2drive only, from the hit log
- steps man a mounted M249 on a truck or post and shoot a soldier in the body: 4 hits drop him - by code only
- steps the DLC's sawed-off or silenced shotgun on a soldier: two shells up close, never one - by code only
- steps a play session with Aiming Overhaul, Sound Overhaul and Outpost Overhaul beside it: the counts hold and bin\fcse.log has no "damage dealt" line - nothing
- steps one run on Steam: 3 FAL body hits drop a soldier - nothing; only GOG was run

## Approvals

- played: 8e20a82 2026-11-06 - alpha4 on Steam, Hardcore: "I feel like this is it now. I can't add anything to it, the experience was right."
- played: ad7a904f 2026-11-14 - world 1 on GOG, with UFCP, Aiming, Flashlight, Sky, Sound, Vehicle and VSS: "I really enjoyed this round."
- played: 90229be9 2026-11-14 - grenades and the flank, world 1 on GOG with the same mods: "Okay this is starting to be really good. I cant stay at one place because I'm smoked out with grenades. They dont aggro on me because they are happy behind their covers and its me who need to make the move. This is perfect."
- played: 4ede99ff 2026-11-19 - the rename from Difficulty Overhaul counted as played, by the user
- played: 3fd16839 2026-12-02 - world 1 on GOG, a drive past a rifleman, then squads and snipers: "yes", it played well (given at the worktree's 0e0fc843, the same code)
- played: b2f315c7 2026-12-03 - the combat log off by default, approved without a game run: "Force an approval for this change"
- played: ed2e5fbe 2026-12-17 - Normal at 14 AK-47 hits from full: "yes it does"
- page text: 43eec16e 2026-12-17 - BBCode and short message: "they are good"
- page text: 9f40bb47 2026-12-31 - BBCode and short message for 0.3.0, the blood out and the rare guns in: "yes" (answer 1 a)

## Checks

- simplify: faee74ac 2026-12-31 - since combat-overhaul-0.2.0
- reach: faee74ac 2026-12-31 - since combat-overhaul-0.2.0

## Release order

- after fcse-1.5.0
- after jackall-1.8.0
- after vortex-0.7.0
- with or after the next Flashlight release, the first that sends its beam
- heavy testing (#8)
- a revision of damage, AI shooting and the health system (user, 2026-11-04)

## Collisions

- flashlight: fixed by moving the guards' sight of the light into this mod - Flashlight no longer hooks CSensorySystem::AdjustFOV, this mod reads its beam on flashlight.beam
- aiming-overhaul: merged by JackAll, no shared field - both edit the guns' entity-library archetypes
- sound-overhaul: merged by JackAll, no shared field - both edit the guns' entity-library archetypes
- UFCP: merged by JackAll, no shared field - both ship gamemodesconfig.xml's DefaultCountersService; this mod changes the hit locations, UFCP the Infamous bleed-out curve
- weapon-customization: merged by JackAll, no shared field - both edit the guns' entity-library archetypes; Weapon Customization only adds model parts to their graphic component and baked descriptor
