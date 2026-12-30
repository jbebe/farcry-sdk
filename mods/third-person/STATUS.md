# Third Person

Purpose: The player's own body: legs and a shadow under the first-person view, and a third-person view on foot and at the wheel.
Stage: active

## Features

- [done] Legs and boots under the first-person view, a stride that follows the movement, two-bone IK - seen in scripted shots (e7c1ccd3); gone while healing, the syringe and the critical heals, the state group Aiming Overhaul stops the lean in - user 2026-11-29: "during a critical heal ... we also need to turn off the legs in 1st person"; user 2026-11-29: "it all works nicely"; cutscenes, ladders, swimming, slopes and turning on the spot checked by the user's playtesting, 2026-11-30 (#44)
- [done] A crouch with the knees out, so the lowered eye sees past them - seen in scripted shots
- [done] The whole body seen from a camera away from the eye, such as DevTools' free camera - seen in scripted shots
- [done] Feet tucked up in the air - user 2026-11-17 checklist: works
- [done] A soft round shadow under the feet in first person - user: "it looks good" (4134a2e5)
- [done] The shadow read from the engine's own view depth and drawn at the engine device's sky pass, with no Direct3D hooks, so it works under dgVoodoo and DLSS injectors and stays after a resize - matches the old build (fc2drive); user 2026-11-14: "they work alright" #63
- [done] A Third-person view control on V, rebindable under Misc, on foot and at the wheel, each switched on its own and kept for the session (db5067a) - user 2026-11-28: "its not a this-or-that where you either get both or none"; works, user 2026-11-28: "third person fixed"
- [done] A game saved over the shoulder loads in first person with the player free to move, saves made before the fix too - user 2026-11-26: "it works with saves" #87
- [done] Third person on foot over the right shoulder: the game's own crosshair, shots landing on it, no iron sights (73a5efe9); the crosshair back after the machete, user 2026-11-17: "yes"
- [done] The aim key brings the camera closer over the shoulder and the crosshair to its tightest - user 2026-11-17 checklist: works
- [done] The gun carried low on the move, raised to aim, fire and for 1 s after a shot - user 2026-11-17 checklist: works
- [done] A pickup, the medicine box, a briefcase, a door or the bazaar computer used over the shoulder plays in first person, then back to third person - Nexus bug, user 2026-11-17: "it works good"
- [done] Map, phone and notebook hidden from the belt in third person - per-frame poll "all works!"; its one-shot rewrite not seen
- [done] Chase camera behind the car at the wheel, orbited by the mouse - moved from Vehicle Overhaul (db5067a), there "works perfectly"
- [done] The driver's whole body at the wheel, the quad's steering centred - moved from Vehicle Overhaul, there "it works!"
- [done] Back in first person at the wheel or on a mounted gun, the car hides the legs as it did before the switch - a player 2026-11-16: "the character's legs will be above the steering wheel"; seen under fc2drive in a Datsun after V twice, and gone with the fix, also when getting in from the outside view, with the hands and gun drawn as before once out of the car; the mounted gun's seat by code only; not played by the user
- [done] The camera on foot pulled in where the ground, a wall or a rock comes between, eased back out (boom)
- [done] No camera collision behind the car, so small leaves stop pulling the view into it, only the terrain floor - #39, user 2026-11-12: "it works!"
- [scrapped] A recognisable full-body or sun-cast shadow - user: "something blurry, something unrecognizable and easy to render"
- [scrapped] Right click swooshing into first person - the user stopped it midway; not re-added unless asked
- [scrapped] A crouch-walk animation - the game has none; user: "keep the crouch as is. I dont care"

## To validate

- V switches the third-person view on foot and at the wheel - under fc2drive both switch
- At the wheel: V out and back, then look down: the wheel covers your knees and feet; the same on a mounted gun - the car under fc2drive, the gun not run

## Approvals

- played: dc366c81 2026-11-30 - approved after the simplify wrap, on top of "it all works nicely"
- page text: 150efa45 2026-11-17 - "played and text approved"

## Checks

- simplify: d178d8e4 2026-12-30 - since third-person-1.0.3, read by the main session: the signal dispatcher through the shared binding, and four lines that take the near depth range off again after a view change in a seat, on the state-group lookup the mod already has; nothing to simplify; before it, 8a4fdabb 2026-11-30 - since third-person-1.0.1; one long line wrapped, the rest already minimal
- reach: d178d8e4 2026-12-30 - since third-person-1.0.3 the near depth range in a seat: the driver's seat seen fixed under fc2drive, entered in first person and from the outside view, the body and gun in front again once out; the gunner's seat is in the same state group and the passenger's is not, by the game's state machine; left: a ladder and a holstered swim take the range off by other calls, where a view change would bring it back the same way, not looked at in game; one situation added to the catalog; before it, 7c0425a8 2026-11-30 - since 82aa8fbb

## Release order

- after fcse-1.5.0

## Collisions

- vehicle-overhaul: fixed by db5067a - both hook SetDriver (patterns wildcard its first 6 bytes); VO 1.0.1 and earlier have their own view on V
- 0x0071AE70: stacks - the input dispatcher every mod with a control mid-hooks; FCSE stacks same-address hooks
- 0x001449B0: stacks - the input pass, which DevTools, Flashlight and Third Person each hook as g_inputPass; FCSE stacks same-address hooks
- 0x00422510: stacks - the engine device's EndScene, which Sky, Aiming, Vehicle and Inventory Overhaul, Third Person and DevTools hook; FCSE chains them
- sky-overhaul: fixed by Sky's half-float linear depth together with this lookup accepting it - Sky stores the engine's linear depth in A16B16G16R16F, the same packing; SceneDepth accepted only A8R8G8B8
