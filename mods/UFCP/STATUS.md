# UFCP

Purpose: Fix the bugs Ubisoft never patched, in the running game or as data fragments, plus a few player preferences; no tweaks and no developer tools.
Stage: active

## Features

- [done] Jackal tapes advance in the southern map - user 2026-11-17: works; pattern missed with Legacy Plugin loaded first (unexplained)
- [done] Bonus content back: the seven predecessor missions and the Primitive and Homemade machetes - same Legacy Plugin miss
- [done] Exit crash: Exit Game closes instead of faulting - verified from the menu; a quit within about a second of a load ending still faults at Dunia+0x4F0590 (GOG) in the stock game, the load's renderer warm-up (CFCXPrepareRendererOperation) giving the camera back to a player already gone: left as it is, user 2026-11-30
- [done] Mouse speed cap: a fast flick turns as far as a slow one
- [done] Menu cursor follows a slow mouse - unreleased; user 2026-11-17: works
- [done] Monocular turns with the mouse like a scope at its zoom, slowed by its field of view as down a gun's sights - unreleased; user 2026-11-17: works; the gamepad keeps the retail 0.1
- [done] Loading screens run at their 30 FPS (high-precision timer)
- [done] CPU and GPU use: no idle spinning, the GPU a frame ahead, no busy-wait frame cap; the engine's single job worker kept
- [done] Many-core startup crash on 32+ logical processors
- [done] Hybrid CPUs run on the performance cores where they have 8+ threads
- [done] Map icons sit still on the paper instead of shifting by less than a pixel (#40) - unreleased; user: "they look as if they are glued to the map" (2026-11-12)
- [done] Grass lit under headlights and flashlights - user: "now its perfect" (2026-10-12); 1.3.1's shadow-casting lights fix unseen; swapped at the engine's own shader creation with no Direct3D hooks, so it works under dgVoodoo and DLSS injectors - unreleased; user 2026-11-18 under dgVoodoo with DLSS 5: "It works" (#63)
- [done] Field of view 65-140 for the view on foot, cutscenes and ladders
- [done] Weapon field of view, the same as the view by default or an angle of its own
- [done] Maximum frame rate through the engine's limiter, 60 Hz by default
- [done] Display mode: borderless
- [done] Weapon switch during a bolt or pump gun's cycle after a shot: the two Preparing_Weapon states added to weapons.gosm's AllowWeaponSwitch, a fragment in a layer again, merged by JackAll 1.9.0 - fc2drive (tests/weapon_switch.py): the pistol up 0.6 s after an M1903 shot against 2.0 s as shipped, the first ~0.35 s of the shot still drops a press; the rifle fires when drawn back; user 2026-11-20: works #81; buddies and special characters switch mid-cycle too, through the same states: kept, user 2026-11-30
- [done] Machete swing: the hand holds the handle through a swing as at rest - the swing's start keeps the machete in the arms' near depth range, which the game took it out of; the weapon field of view's own swing hold removed, made redundant - unreleased; user 2026-11-27: "it works!"
- [done] Critical healing on Infamous: the single-player HealthDegenerationLevels name InfamousDegenerationRate in place of the missing InfamousHealTime, so the last bar bleeds out and the healing animations play - a gamemodesconfig.xml fragment in the layer; asked for on Nexus - unreleased; user 2026-11-28: "let's call it validated now", not run in game
- [new] Mouse speed cap as data: maxOutput raised or dropped on the six MouseFilter lines of inputactionmapcommon.xml, in place of the mouse-filter hook - cheaper-route sweep 2026-12-09, load path verified in code
- [new] A mounted gun's hits take the hit severity of the gun the player carries, so with an AS50 in hand every body hit from a mounted gun would kill - read from CFCXCountersComponentAI::DamageHealth 2026-12-30, not seen in game
- [scrapped] The fishing boat's wheel drawn in front of the hands holding it - not a game bug: gone with Map Overhaul's boat changes, user 2026-11-29: "the wheel occlusion is fixed with the map overhaul changes"
- [scrapped] Ships as a JackAll layer with the monocular's gamepad look speed 0.061 - dropped by the user 2026-11-17; a plain DLL
- [scrapped] Processor affinity option - removed in 1.3.0; the game's processors are chosen for it
- [scrapped] Extra job workers - the engine's jobs crash when two run at once (1.3.0)
- [scrapped] Skip intro and skip title screen - moved to DevTools before UFCP's first release

## To validate

## Approvals

- played: 3056ed3 2026-11-18
- played: 9c9a8ac3 2026-11-20 - "I verified it all" (#78-#81 and the head-hit punch), counted as played by the user
- page text: 2859eedb 2026-11-21 - BBCode and short message checked: "I read it"
- played: 75103652 2026-11-28 - "done" (the machete swing and Infamous healing)
- page text: 75103652 2026-11-28 - BBCode and short message checked: "done"
- played: b39b8d6f 2026-11-30 - "All tested and approved" (the ten lines of the reach test card, at 0d73fae8; moved past b39b8d6f, which changes only a test, user 2026-11-30)

## Checks

- simplify: b39b8d6f 2026-11-30 - since ufcp-1.5.0; the map-icon fix's freed-map check and its test clean, the test's car spawned and its save made through fc2drive
- reach: b39b8d6f 2026-11-30 - since 82aa8fbb

## Release order

- after fcse-1.5.0
- after jackall-1.9.0
- after vortex-0.8.0

## Collisions

- combat-overhaul: merged by JackAll, no shared field - both ship gamemodesconfig.xml's DefaultCountersService; Combat Overhaul changes the hit locations, UFCP the Infamous bleed-out curve
- wristwatch: merged by JackAll, no shared field - both add states to weapons.gosm.xml's AllowWeaponSwitch; UFCP the two Preparing_Weapon states, Wristwatch the watch's idle
- sky-overhaul: fixed by design: Sky never swaps the grass spot-light shaders and that pass writes no Z - grass shaders
- 0x00345C70: stacks - UFCP's frame-limiter and DevTools' precache mid-hooks sit 0x4A1 bytes apart on both builds, neither inside the other's pattern
