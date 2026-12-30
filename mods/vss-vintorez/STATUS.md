# VSS Vintorez

Purpose: Replace the single-player Dart Rifle with a VSS Vintorez, as data and art only.
Stage: maintenance

## Features

- [done] The VSS mesh in all five LOD tiers on the Dragunov's skeleton, with collision, muzzle socket and refitted bounding boxes
- [done] Textures at retail's tier, with a worn look that grimes as the weapon degrades
- [done] Steel that reads as metal through a faint cube map, and the wood graded reddish-brown with a varnish shine
- [done] The weapon on the ground: both pickups with their full part lists
- [done] HUD, bazaar and weapon-select icons
- [done] The name in all eleven shipped languages
- [done] Semi-automatic, ten rounds off the sniper ammo pool, the Dragunov's jam and break behaviour
- [done] The Dart Rifle's kill on any body hit and short suppression radius kept - deliberate, a stealth weapon
- [done] Impact level 7, the MAC-10's, in place of the Dart Rifle's 5: a red barrel goes off on the 10th hit (the AK's 6th, the old VSS's 14th), an outpost's ammo box on the 3rd - user played it: "vss: 10 bullet for red barrel, vss: 3 bullet for ammo box", kept at 10 #84; the shot going through one body or thin cover with 1 left, killing behind by the Kill severities (inferred), kept - the user's pick (2026-12-01)
- [done] Shot sound, first and third person - user 2026-11-18: validated, before the re-encode
- [done] Reload animation, registered under the dragunov package, with 17 MOVE fragments
- [done] Aiming Overhaul's scope in the VSS's own glass: its PSO ocular measured on its mesh, centre (0, -0.0469, 0.1262), radius 0.0123 m, with Aiming Overhaul's PSO reticle; the eyepiece values before it were "everything works perfectly" with AO - players 2026-12-22 and 12-27: "The PIP scope is over the actual scopes model"; under fc2drive with Aiming Overhaul 1.6.2 the picture of 1.1.2 floats above the scope, and this layer's sits in the ocular with the reticle; not played by the user
- [done] The shot banks 004bf5e9 and 004bf5eb re-encoded from the source clip with the current encoder, out of the IMA-ADPCM layout JackAll wrote before 2026-10-09 that gave a click and a muffled shot - user 2026-11-18: "vss shot is heard"
- [scrapped] Wood on its own material (DART_RIFLE_METAL is free) for a wood-only highlight - dropped by the user
- [scrapped] A normal map through a Generic material - dropped by the user; it would lose the worn look
- [scrapped] The multiplayer dropped pickup - skipped on the single-player rule, it still has no barrel

## To validate

- With Aiming Overhaul: down the VSS's scope the gun stays in view and the zoomed view and PSO reticle sit in its ocular - seen in fc2drive's pictures

## Approvals

- played: 78fc39d7 2026-12-01 - "I played and approve", the card's reload line with it
- page text: 78fc39d7 2026-12-01 - with the MAC-10 and JackAll 1.10.0 lines: "I re-read the page text"

## Checks

- simplify: 6d0a06af 2026-12-30 - since mod-vss-1.1.2, data only, three values in the scope's archetype; before it, 78fc39d7 2026-12-01 - since mod-vss-1.1.1; data and text only, the user: "simplify not needed"
- reach: 6d0a06af 2026-12-30 - since mod-vss-1.1.2 the scope's ocular values, data that only Aiming Overhaul reads: without it the game's own scope is untouched; seen with Aiming Overhaul 1.6.2 under fc2drive; before it, 9c0a21c6 2026-12-01 - since mod-vss-1.1.1

## Release order

- after fcse-1.4.0
- after aiming-overhaul-1.1.0
- after jackall-1.10.0
- after vortex-0.8.1

## Collisions

- aiming-overhaul: fixed by loading the VSS after Aiming Overhaul - both set the Dart Rifle's scope keys
- sound-overhaul: fixed by loading the VSS after Sound Overhaul - both ship the Dart Rifle's shot banks 004bf5e9 and 004bf5eb
