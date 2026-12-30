# Legacy Plugin

Purpose: The Dunia.dll half of legacy community mods' preference tweaks as FCSE settings that default to the game as shipped; no fixes, no data layer.
Stage: maintenance

## Features

- [done] Briefings keep control - Scubrah's Patch
- [done] Keep weapon on rescue - Scubrah's Patch
- [done] No forced buddy rescues - Scubrah's Patch
- [done] No reputation drop - Scubrah's Patch
- [done] Hide diamond message - Scubrah's Patch
- [done] No blinking pickups - Realism Plus, FC2JackalFix
- [done] No save icons on map - Realism Plus
- [done] Limited saving - Realism Plus, FC2JackalFix
- [done] Brown filter - on by default, as the game ships; Scubrah's Patch, FC2JackalFix
- [done] No hit indicator - FC2JackalFix
- [done] HUD fade-out: always hidden, 1-60 s or always shown - FC2JackalFix
- [done] Skip tutorial pop-ups, or pop-ups and hints - FC2JackalFix
- [done] Aim toggle - FC2JackalFix; the map's monocular too, which the source mod leaves out - a player 2026-10-30: "Monocular doesn't seem to be affected by toggle aim"; under fc2drive a tap keeps the zoom until the next tap, a hold lowers on release, and with the option off a tap lowers as in the game; not played by the user
- [done] Sprint toggle - FC2JackalFix; a tap after a run that ended on its own sprints again - a player 2026-10-30: "it stops sprinting after you press shift"; under fc2drive that tap gave 3.8 m/s before and 6.9 m/s with the fix, and a tap during a run still stops it; not played by the user
- [done] Sprint turn - FC2JackalFix
- [done] No rim lighting - FC2JackalFix
- [done] No sprint and aim blur - FC2JackalFix
- [on hold] Skip tutorial hints takes down only the game's own tutorial hints: at that level it hides every floating hint as it appears, Weapon Customization's selector hint too (user 2026-12-15: kept as an item, not now)

## To validate

- Aim toggle on, the map out: a tap of aim keeps the monocular up and a second tap lowers it; the map key does nothing while it is up, as while aim is held - fc2drive only
- Sprint toggle on: run, stop, walk on and tap sprint: the run starts at that tap - fc2drive only

## Approvals

- played: c8e9531 2026-10-15 - the user checked all 17 tweaks in game: they work
- page text: dd2c12c 2026-11-18 - the user read nexus-description.bbcode and nexus-summary.txt: OK

## Checks

- reach: 5599022b 2026-12-30 - since legacy-plugin-1.0.2 the two toggles, read by the main session and run under fc2drive: with either option off the new hooks only clear their latch and the game's own behaviour was measured; the monocular's latch ends wherever the game lowers it itself (the map put away, an action map without its release); mounted guns and passenger seats already went through the sights' latch, the mortar and the IED have signals of their own; Aiming Overhaul's hook on the sprint press stacks as before; left: the aim latch keeps a tap the same way when the sights come down on their own, not changed
- simplify: 5599022b 2026-12-30 - since legacy-plugin-1.0.2, read by the main session: the latch a small struct used for the sights and the monocular, one condition added to the sprint press; nothing to simplify; before it, e6683940 2026-12-01 - since legacy-plugin-1.0.1; nothing changed since the tag

## Release order

- after fcse-1.5.0

## Collisions

- 0x0071AE70: stacks - the input dispatcher every mod with a control mid-hooks; FCSE stacks same-address hooks
- aiming-overhaul: stacks - both mid-hook the sprint press (0x00144630, Steam); Aiming Overhaul skips it down a scope while the breath is held, the sprint toggle only times the keyboard press, and a skipped press leaves no sprint to latch; FCSE stacks same-address hooks
