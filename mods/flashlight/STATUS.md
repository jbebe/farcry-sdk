# Flashlight

Purpose: A flashlight on its own rebindable control, with a click and a HUD icon, whose beam a mod modelling the guards' sight can read.
Stage: maintenance

## Features

- [done] Flashlight control on L, rebindable, named in every language the game ships
- [done] A real spot light at the head: the headlights' warm white, 25 m, casting shadows
- [done] Switch click, from an unused game sound, with the light coming up just after it
- [done] HUD icon above the diamond counter, on or off, shown only with the rest of the HUD when R shows it and for as long, a toggle changing it unseen - user 2026-11-29: "flashlight should not trigger an icon show event"
- [done] Cone (small, medium, large) and Shadows settings in the Mod Configuration Menu
- [done] The beam sent on FCSE's flashlight.beam channel every frame it is on, for other mods - read by Combat Overhaul, fc2drive-checked
- [done] Off in vehicles: getting in switches it off with its click
- [done] Works in safe houses and briefing rooms
- [done] No crash when part of the game can't be hooked; what is left out is logged in fcse.log
- [done] Combines with other mods' controls, HUD parts and HUD dependency lists
- [done] Own sound ids moved out of Sound Overhaul's 0x00FC block into 0x00FA, packed from 0x00FA0000: one prefix per mod - user: "changes in instance 3 are verified"
- [scrapped] Guards see the light without Combat Overhaul: Flashlight's 1.2.1 sight rules whenever nobody hears flashlight.beam - user 2026-11-17: "too risky. let's keep the light notice in difficulty"
- [scrapped] Light as a noise, a plain 15 m radius - user chose the beam rule
- [scrapped] Guards see it on their own: lit counts as just fired, all around inside the beam, 60 m in the dark - moved into Combat Overhaul, user 2026-11-14: "flashlight mod doesnt change AI behavior"

## To validate

- range, a gun in hand: L switches the light with no icon coming up; R brings it up with the rest of the HUD in the light's state and it fades with the HUD; L while it is up changes it on the spot; R again while it is up keeps it up without a flicker - not seen

## Approvals

- played: 1d366b0d 2026-11-17 - "it works alright"
- page text: ec69a311 2026-11-17 - "yes", BBCode and short message checked
- page text: 4ede99ff 2026-11-19 - Difficulty Overhaul renamed to Combat Overhaul in it, counted as read, by the user

## Checks

- simplify: 6d24fd7 2026-11-15 - since flashlight-1.2.1
- reach: 31d7cae3 2026-11-29 - since 4b9384d2

## Release order

- after fcse-1.5.0

## Collisions

- vehicle-overhaul: deploy apart - user 2026-10-08: "flashlight is not needed, dont deploy it"; the hooks don't clash
- map-overhaul: fixed by 137373d1 - its pause-listener pattern starts 10 bytes in, past the instructions Flashlight's hook overwrites
- combat-overhaul: fixed by moving the guards' sight of the light into Combat Overhaul - Flashlight no longer hooks CSensorySystem::AdjustFOV, Combat Overhaul reads its beam on flashlight.beam
- inventory-overhaul: fixed by 98535d3c - the notebook's bare quads took no flashlight light; page.py cuts them into cells
- tales-of-africa: merged by JackAll, no shared field - both edit hud.mgb; each adds its own areas, materials and exports, and every name both ship is identical
- 0x0071AE70: stacks - the input dispatcher every mod with a control mid-hooks; FCSE stacks same-address hooks
- 0x001449B0: stacks - the input pass, which DevTools, Flashlight and Third Person each hook as g_inputPass; FCSE stacks same-address hooks
- aiming-overhaul: merged by JackAll, no shared field - both edit hud.mgb's area #F2CDBA4C; this mod adds its own element there, Aiming Overhaul only hides the red flash's placing, and JackAll pairs elements by name
- dialog-system: merged by JackAll, no shared field - both edit hud.mgb; each adds its own areas and exports, Dialog System its list of answers to the page #F2CDBA4C, and JackAll pairs elements by name (merge build in copy 3, 2026-11-24)
- 0x0065AEA0: stacks - CXGame::Update, which Flashlight and Dialog System hook for their per-frame work; FCSE stacks same-address hooks
