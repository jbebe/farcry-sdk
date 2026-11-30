# UFCP

Purpose: Fix the bugs Ubisoft never patched, in the running game or as data fragments, plus a few player preferences; no tweaks and no developer tools.
Stage: active

## Features

- [done] Jackal tapes advance in the southern map - user 2026-11-17: works; pattern missed with Legacy Plugin loaded first (unexplained)
- [done] Bonus content back: the seven predecessor missions and the Primitive and Homemade machetes - same Legacy Plugin miss
- [done] Exit crash: Exit Game closes instead of faulting - verified from the menu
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
- [scrapped] The fishing boat's wheel drawn in front of the hands holding it - not a game bug: gone with Map Overhaul's boat changes, user 2026-11-29: "the wheel occlusion is fixed with the map overhaul changes"
- [scrapped] Ships as a JackAll layer with the monocular's gamepad look speed 0.061 - dropped by the user 2026-11-17; a plain DLL
- [scrapped] Processor affinity option - removed in 1.3.0; the game's processors are chosen for it
- [scrapped] Extra job workers - the engine's jobs crash when two run at once (1.3.0)
- [scrapped] Skip intro and skip title screen - moved to DevTools before UFCP's first release

## To validate

- range, Third Person in: a machete swing over the shoulder, and the Primitive and Homemade machetes (Options, Game) in first and third person - nothing
- range, a car and a mounted gun spawned: a fast mouse flick in the car, on the gun and down a scope turns as far as a slow one - nothing
- range, Field of view 65 then 140, Aiming Overhaul and Third Person in: the scope's and the monocular's zoom, a mounted gun, a turret and the glider, and Third Person's camera against the setting - nothing
- range, Weapon field of view 45 then 140, Aiming Overhaul in: the scope's picture-in-picture against the gun drawn around it - nothing
- range, Maximum frame rate off, Sky Overhaul and Aiming Overhaul in: the sun's glare and the scope's picture keep up with a fast turn - nothing
- save world1: the map out, quickloaded three or four times, then out again: the icons still sit still on the paper - fc2drive (tests/map_icons_load.py): no crash over 4 loads on foot and 2 from a Datsun's seat, twice; the DLL before the fix crashed in the 4th; a quit straight after a load ends in a stock fault at Dunia+0x4F0590 (GOG), the load's renderer warm-up (CFCXPrepareRendererOperation) giving the camera back to a player already gone, left as it is by the user 2026-11-30: the test waits 2 s before its quit (0.5 s faulted 1 in 3, 1 s clean twice); the main menu straight after a load is clean, and without UFCP the stock quit crash comes first
- save world1, Map Overhaul in: reading the sheet with the mouse, which UFCP's monocular curve slows by the zoom - nothing
- save world1, Map Overhaul in, Field of view 65, 110 then 140: the sheet's reach and its icons on foot, in a boat and in third person - nothing
- save world1, Weapon field of view 45 then 140: a door's or a ladder's animation - nothing
- steps Infamous, Combat Overhaul and Third Person in: the last bar bleeds out, a heal in first and third person, then a buddy rescue - nothing

## Approvals

- played: 3056ed3 2026-11-18
- played: 9c9a8ac3 2026-11-20 - "I verified it all" (#78-#81 and the head-hit punch), counted as played by the user
- page text: 2859eedb 2026-11-21 - BBCode and short message checked: "I read it"
- played: 75103652 2026-11-28 - "done" (the machete swing and Infamous healing)
- page text: 75103652 2026-11-28 - BBCode and short message checked: "done"

## Checks

- simplify: 08791c22 2026-11-28 - since ufcp-1.5.0; the machete swing fix tightened on 2026-11-27, the Infamous healing fragment and its doc lines clean
- reach: b7d468e8 2026-11-30 - since 824bd4fb; b7d468e8 changes only the map-icon test's wait before its quit

## Release order

- after fcse-1.5.0
- after jackall-1.9.0
- after vortex-0.8.0

## Collisions

- combat-overhaul: merged by JackAll, no shared field - both ship gamemodesconfig.xml's DefaultCountersService; Combat Overhaul changes the hit locations, UFCP the Infamous bleed-out curve
- sky-overhaul: fixed by design: Sky never swaps the grass spot-light shaders and that pass writes no Z - grass shaders
- 0x00345C70: stacks - UFCP's frame-limiter and DevTools' precache mid-hooks sit 0x4A1 bytes apart on both builds, neither inside the other's pattern
