# DevTools

Purpose: The developer side of Far Cry 2 for modders and reverse engineers - console, cheats, cameras, overlay, test range, remote control - kept out of what players install.
Stage: active

## Features

- [done] Savegame launch: -load <name>.sav boots straight into the save - run, works
- [done] Skip intro movies and the title screen - moved from UFCP
- [done] Multiple instances: a second copy starts alongside the first - unseen
- [done] Developer console: the ~57 developer-only commands listed and run
- [done] Invincibility that holds, the vehicle the player is in included
- [done] Infinite ammo with syringes still spent
- [done] Unlock all weapons across every act
- [done] Diamonds as a target that never reaches the save
- [done] Noclip and Freecam keys
- [done] Pause on P: the game clock stopped and the free camera through the frozen world
- [done] FPS counter
- [done] AI view: what each soldier sees of the player, drawn in the world - toggle works in game (2026-10-26)
- [done] Bullet impacts: an unlit dot where each bullet hits, like CS2's impact markers - the player's red, soldiers' another colour, drawn over the finished frame in exact colour, hidden only by what stands more than 0.1 m in front of the hit (user 2026-12-20: "1 b, 2 0.1m"), 4 seconds, a few pixels at any distance; a toggle in the overlay and the settings page, off by default (user 2026-12-20: "1 b, 2 a, 3 a, 4 a") - built, not run
- [done] Skip system detection
- [done] Fast loading, on by default
- [done] Session log (-perftest): a per-frame CSV with CPU, memory and VRAM samples, for /perftest - fc2drive-run 2026-11-10: no CSV without the switch, one with it
- [done] Overlay on Home: the command catalog, pinned tabs, and windows from other plugins through devtools_api.h
- [done] Overlay, AI view, frame stats and fc2drive's screenshots through the engine's Present, EndScene and Reset, with no Direct3D hooks, so they work under dgVoodoo and DLSS injectors - fc2drive drove a run end to end under dgVoodoo #63
- [done] Command API: console lines and Lua on the game thread, a 277-command catalog - run, works
- [done] Environment tab: the clock and forced storm, rain and wind - forcing confirmed in game 2026-09-13
- [done] Weather tab: a button per Sky Overhaul weather to hold it, Timeline to let it run, a storm cell put down, and the weather overhead, read through its sky_overhaul_weather.h - fc2drive's skycell pictures 2026-11-20, the tab itself unseen
- [done] Diagnostics tab: frame, GPU and memory against a benchmark baseline
- [done] Lua tab, with script errors and System:Log lines caught
- [done] Spawner: vehicles and soldier squads - soldiers seen 2026-10-25
- [done] Armory: gives a gun, Ammo slider and Health % for the gun in hand - user-confirmed
- [done] Armory: the DLC's silenced shotgun, sawed-off shotgun and crossbow - user 2026-11-13: "devtools fix works"
- [done] Test range world, testrange - travel from world1 crashes the GOG build (Dunia+0x4CFD33), cause unknown
- [done] Range tab: a scenario per Combat Overhaul checklist row - seen 2026-10-25; arena start facing probably wrong (unchecked)
- [done] Range grass field, grass crest and tamarix bush arenas, three patrol routes - fc2drive-run 2026-11-03/04, not played
- [done] Range acacia grove west of the grass field - not deployed (signal the user first), unseen
- [done] Range tree garden west of the hub: one of each main tree species along x 70, y 150 to 370 - built for Vegetation Overhaul's tree wind (2026-11-23), fc2drive-run and watched by the user in those runs, not played
- [in progress] Range guard post at (416, 160): a marker in the range's mapsdata, four placed soldiers and their guard points - built for Outpost Overhaul, packs and lints, never loaded
- [in progress] Range road-patrol loop east of the hub, 889 m past the guard post, with a Wrangler and a Rover M249 ghost patrol on it - built for Outpost Overhaul, packs and lints, never loaded
- [done] Remote control over a named pipe (-devtoolsremote): state, goto, actions, shots, recordings - run, works 2026-10-30
- [done] Remote control for automated tests: absolute look, camera and stance in state, spawn and clear, entity health and components, soldiers' sight, any mod's setting, pause - run, works 2026-11-09
- [done] Remote control: one pipe per install, named after its folder, so game copies run side by side - built, not run
- [done] Remote control: `send <channel> <text>` to a plugin listening on an FCSE channel - built, not run
- [done] Remote control: `jammed` in state, whether the gun in hand is jammed - run, works 2026-11-20 (Inventory Overhaul's #79 check)
- [in progress] Remote control: `buy <item>` marks an arms dealer's item bought through the engine's own purchase record (the name on the wallet's bought list and its "bought_item" signal), no diamonds, refusing a name the shop does not list or one already bought; for Weapon Customization's tests - built, not run
- [new] Remote control: entities of an archetype near the player, through the engine's sphere query - deferred, no test needs it yet
- [new] Remote control: each soldier's current brain task, to replace Combat Overhaul's -braintrace in tests
- [in progress] A button on the Armory tab, "Buy all accessories", and the remote command `buyaccessories`, that buy all eight of Weapon Customization's arms-dealer accessories in the current save, free, through the shop's own purchase record, skipping those already bought; they stay bought in that save (user 2026-12-15: "1 b", rather than a toggle that leaves the save alone) - the remote's path seen to open every key on the AK-47 and FAL (fc2drive)
- [done] Combat log (-combatlog): hits on the player, his hits on soldiers and deaths, and every mod's lines from FCSE's combat channel, in one session file; fight_report.py moved here - fc2drive damage run, GOG 2026-11-11

## To validate
- Test range, the overlay's Armory tab, Bullet impacts on: shoot a wall and the ground: bright red dots that last 4 s, never covered by the bullet hole, dust or smoke; a spawned squad's fire: blue; a wall between you and the dots hides them; P pause keeps them; AI view on too: both draw
- Test range with Aiming Overhaul, Bullet impacts on: fire into sand close up: the dirt still flies and the dots show; scoped: the dots show in the scope's picture where the hits are
- Test range, a spawned vehicle with a mounted gun, Bullet impacts on: your shots from its gun leave red dots
- Bullet impacts on, dots showing, load a save: no dot from before the load appears

- Test range with Weapon Customization: the overlay's Armory tab, "Buy all accessories": then use on the AK-47 names keys 1, 2 and 3; a second click changes nothing; without Weapon Customization a line under the button says the item is not in the shop - the remote command's path seen (fc2drive), the click not tried

- On the shared Dunia bindings everything works as before: console, free camera, god mode, weather and time, spawning, the Range tab, the AI sight and hit logs - fc2drive on GOG: state, give, entity, spawn, sight, invincibility, time of day and Lua held; console, free camera, Range tab and hit log not driven
- A second copy of the game starting beside the first - unseen
- The Range tab's arena start facing - probably wrong, unchecked
- The grass field, grass crest and tamarix bush arenas - fc2drive only
- The Range tab's Guard post: four soldiers at their points by the post, and its marker on the map
- The range's road-patrol loop: a patrol car drives the ground without a road, and the ghosts become cars once the player is 128 m away
- The overlay on Home and its windows through the engine's Present, without and under dgVoodoo - fc2drive saw the FPS readout and the AI view only
- The Weather tab: each weather's button changes the sky at once and lights up, Timeline lets it go, and Storm, Rain and Wind forced on the Environment tab still win; with a DevTools-config.ini from before, Weather still shows as a tab
- The Player tab's Start a malaria attack: Minor and Major each start an attack at once, in a town with people talking too - nothing seen yet
## Approvals

## Checks

- reach: 597d690d 2026-12-20 - since b29f92a1

## Release order

- after fcse-1.5.0

## Collisions

- vehicle-overhaul: fixed by VO's dispatcher hooking the function entry, stacked on DevTools' hook - the same function entry
- map-overhaul: fixed by Map Overhaul's pause-listener patterns starting 10 bytes in - the pause listener's entry, which DevTools hooks
- 0x0071AE70: stacks - the input dispatcher every mod with a control mid-hooks; FCSE stacks same-address hooks
- 0x001449B0: stacks - the input pass, which DevTools, Flashlight and Third Person each hook as g_inputPass; FCSE stacks same-address hooks
- 0x00422510: stacks - the engine device's EndScene, which Sky, Aiming, Vehicle and Inventory Overhaul, Third Person and DevTools hook; FCSE chains them
- sky-overhaul: stacks - both hook the engine device's EndScene, which FCSE chains
- 0x00118AE0: stacks - the environment manager's wind push, which DevTools and Sky Overhaul hook; DevTools loads first in name order, so its forcing runs beneath Sky's weather and wins
- 0x0011B480: stacks - the environment manager's rain update, which DevTools and Sky Overhaul hook; DevTools loads first in name order, so its forcing runs beneath Sky's weather and wins
- 0x00422630: stacks - the engine device's Reset, which Aiming, Vehicle and Inventory Overhaul and DevTools hook; FCSE chains them
- 0x00345C70: stacks - DevTools' precache and UFCP's frame-limiter mid-hooks sit 0x4A1 bytes apart on both builds, neither inside the other's pattern
- 0x000FAAB0: stacks - CWeaponFireBulletProperties::SpawnBulletPuff, which Aiming Overhaul and DevTools hook at entry; FCSE stacks same-address hooks
