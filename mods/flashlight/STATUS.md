# Flashlight

Purpose: A flashlight on its own rebindable control, with a click, whose beam a mod modelling the guards' sight can read.
Stage: maintenance

## Features

- [done] Flashlight control on L, rebindable, named in every language the game ships
- [done] A real spot light at the head: the headlights' warm white, 25 m, casting shadows; it follows a cutscene's or the free camera's view, its beam too, and stays on through a quickload: kept, user 2026-11-30
- [done] Switch click, from an unused game sound, with the light coming up just after it
- [done] Cone (small, medium, large) and Shadows settings in the Mod Configuration Menu
- [done] The beam sent on FCSE's flashlight.beam channel every frame it is on, for other mods - read by Combat Overhaul, fc2drive-checked
- [done] Off in vehicles: getting in switches it off with its click
- [done] Works in safe houses and briefing rooms
- [done] No crash when part of the game can't be hooked; what is left out is logged in fcse.log
- [done] Combines with other mods' controls
- [done] Own sound ids moved out of Sound Overhaul's 0x00FC block into 0x00FA, packed from 0x00FA0000: one prefix per mod - user: "changes in instance 3 are verified"
- [scrapped] Guards see the light without Combat Overhaul: Flashlight's 1.2.1 sight rules whenever nobody hears flashlight.beam - user 2026-11-17: "too risky. let's keep the light notice in difficulty"
- [scrapped] HUD icon above the diamond counter, on or off, shown with the rest of the HUD on R - user 2026-11-30: "Let's remove the HUD feature of the flashlight. No hud change."; user 2026-11-30: "tested, done"
- [scrapped] Light as a noise, a plain 15 m radius - user chose the beam rule
- [scrapped] Guards see it on their own: lit counts as just fired, all around inside the beam, 60 m in the dark - moved into Combat Overhaul, user 2026-11-14: "flashlight mod doesnt change AI behavior"

## To validate

- range, a mounted gun and a turret spawned, the light on: on the mounted gun it follows the view, and getting on the turret switches it off with one click - nothing
- range, Third Person in, the light on: the light and its beam start at the camera behind the player - nothing
- range, Aiming Overhaul in, the light on: scoped, the light looks right in the picture-in-picture - nothing
- range: L then Esc within a fifth of a second switches the light all the same; typing l in the DevTools console does not switch it - nothing
- save world1, the light on: getting into a boat and onto the hang glider switches it off with one click - nothing
- save world1, the light on: a ladder, a heal and a sleep keep it as it is, L doing nothing there - nothing
- save world1, the light on at night: a cave, an interior and a sandstorm, how it looks and the frame rate - nothing
- steps from world 1 to world 2 with the light on: it is off on arrival, and L works - nothing

## Approvals

- played: 235da1ab 2026-11-30 - "tested, done"
- page text: ec69a311 2026-11-17 - "yes", BBCode and short message checked
- page text: 4ede99ff 2026-11-19 - Difficulty Overhaul renamed to Combat Overhaul in it, counted as read, by the user

## Checks

- simplify: 61ebaa72 2026-11-30 - since flashlight-1.3.0; the HUD removal complete, the quickload test clean
- reach: 61ebaa72 2026-11-30 - since 82aa8fbb

## Release order

- after fcse-1.5.0

## Collisions

- vehicle-overhaul: deploy apart - user 2026-10-08: "flashlight is not needed, dont deploy it"; the hooks don't clash
- map-overhaul: fixed by 137373d1 - its pause-listener pattern starts 10 bytes in, past the instructions Flashlight's hook overwrites
- combat-overhaul: fixed by moving the guards' sight of the light into Combat Overhaul - Flashlight no longer hooks CSensorySystem::AdjustFOV, Combat Overhaul reads its beam on flashlight.beam
- inventory-overhaul: fixed by 98535d3c - the notebook's bare quads took no flashlight light; page.py cuts them into cells
- 0x0071AE70: stacks - the input dispatcher every mod with a control mid-hooks; FCSE stacks same-address hooks
- 0x001449B0: stacks - the input pass, which DevTools, Flashlight and Third Person each hook as g_inputPass; FCSE stacks same-address hooks
- 0x0065AEA0: stacks - CXGame::Update, which Flashlight and Dialog System hook for their per-frame work; FCSE stacks same-address hooks
