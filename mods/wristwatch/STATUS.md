# Wristwatch

Purpose: A watch worn on the left wrist that shows the game's time, raised on its own key, and able to fast-forward time.
Stage: unfinished

## Features

- [done] The stock watch at half size on Reuben's leather strap, sunk into the wrist and worn at all times, the strap's one opening under the case - user 2026-12-08: strap, size and sink picked from renders; 2026-12-09 in game: "the watch and its position is good"
- [done] The watch without its hang loop, a watch shape only - user 2026-12-09: "perfect"
- [done] Worn on the inside of the wrist, as soldiers wear it: the watch and strap turned 180 degrees round the arm, 12 o'clock toward the thumb; the one derived model kept - user 2026-12-09: "the renders look very good", in game "the watch and its position is good"
- [done] The strap shifted 3 mm toward the watch on Warren Clyde's, Marty's, Andre's, Frank's, Paul's and Xianyong's arms - user 2026-12-09 from in-game shots of every arm in the G3 idle (tmp\derived\wristwatch-study\g3\): "now perfect"
- [done] Its own seat per character, by the arm model worn, measured on the inside of the wrist (model\fit.md): the base fit for nine arms, the arm Flora, Michele and Nasreen share 5.9 mm out; every arm seen in game in the G3 idle (tmp\derived\wristwatch-study\g3\) - user 2026-12-09: six needed the strap shift above, the rest as they are
- [in progress] Its hands show the game's time
- [in progress] A rebindable key, 6, raises the wrist to read it and puts the held item away, a gun or a gadget such as the map; a toggle, and a weapon's or the map's key puts the watch away for that item, as between any two held items; Esc opens the pause menu, at a bed it ends the dial as in the stock game; nothing at the wheel - user 2026-12-10: "doesn't work like the other equipments like map and weapons", "esc should not cancel the watch view, it should bring up the pause menu"
- [done] The arm clips: the left arm brings the worn watch to where the stock watch is held, raised from below with the palm to the eye, its idle looping without a seam; the right arm the game's own, only its thumb and index closed onto the worn bezel (a carried-over right hand jerked in game, one made for the hold was stopped) - user 2026-12-09: "The anim of the right hand is good", then "everything works now"
- [in progress] The bed raises the same wrist view; the palm-held watch never shows
- [in progress] Fast-forward outdoors from the dial, a setting: once a safehouse is unlocked, on foot, where the map could be raised, with no enemies alerted; the player's own view, no heal and no autosave
- [in progress] While the clock runs fast, at a bed too, the AI ignores the player and nothing hurts them

## To validate

- steps a save past the first safe house, outdoors: the watch on the wrist with a gun in hand, the hands at the game's time; walk, sprint, heal, open a door, get into a car and out, ride a bus: the watch stays on the wrist and the strap out of the skin - seen on Josip only; the hands "I think they did"
- steps the same: with the map out, 6 swaps it for the watch, and 6 again brings the map back; with the watch up and the dial closed, 1 to 4 and 5 put it away for that weapon or the map; again with the dial open: afterwards W walks and A and D strafe, the dial's keys gone; pick up a gun from the ground with the watch up: you hold that gun; in a safe house 1 to 4 do nothing with the watch up, as in the stock game; Esc with the watch up opens the pause menu once, and Resume brings you back to the watch; at a bed Esc ends the dial with no pause menu, and 1 to 4 do nothing there - the first build ignored the keys (the watch's idle was in no switch group): "nothing really changed"
- steps the same: 6 raises the wrist and puts the gun away, 6 lowers it and the gun comes back; 6 during a reload, a jam, aiming down the sights and sprinting; in water 6 does nothing; with the watch up, step onto a ladder and to a mounted gun: it lowers and the gun comes back - the raise and the dial seen; the lowering and the gun's return not reported
- steps the same: dial with A and D, confirm with E: the clock runs to the time chosen, the watch lowers, the gun returns; Esc, F5 and F9 do nothing during the run, and F5 with the watch raised does nothing; the hands and the bezel turn, the right thumb and index on the bezel as before the rebake against the watch without its hang loop - the bezel turned ("the bezel now works") before the clean-up took out the pose hooks, to be seen again; the skip not reported
- steps the same, mercs near but unaware: a 2 h skip; they do not notice or hurt you, and act normally afterwards; again with Combat Overhaul installed - nothing
- steps the same: Esc > save with the watch raised, then load it: the gun, the controls and 6 work - nothing
- steps the same, with an objective running: a skip, then the controls and the pause menu work - nothing
- steps a safe house: 6 inside it; then the bed: the same wrist view, the bezel turning with A and D, no watch in the palm; E wakes you, and the sleep heals and saves as stock; quit, restart and load that autosave: enemies see you and bullets hurt - nothing
- steps a save made with the mod: load it without the mod, and a save made without it loaded with the mod - nothing
- steps with Inventory, Aiming and Third Person Overhaul installed: 6 with a second gun, with the notebook open (it swaps the notebook for the watch) and mid-lean, and use stays on Aiming Overhaul's F; the outside view shows the watch seated on the body's wrist, not sunk or floating - nothing


## Approvals

- played: cc7d63b3 2026-12-10 - ticked "Played" in the release tracker after a run on copy #3 with Inventory, Aiming, Third Person and Combat Overhaul, the arm banks rebaked


## Checks

- reach: 0e5d74a9 2026-12-10 - since 82aa8fbb; the switching fix's own passes over 6ec71d2f~1..c428bab3 (fd7c7380 its fix) and c0574c01..0e5d74a9, the UFCP merge settled by JackAll's Two_mods_adding_to_one_group_both_land
- simplify: 0e5d74a9 2026-12-10 - since f44434dd; 75823bfa..2254158d on top of the 2026-12-08 pass, the banks baking byte-identical before and after; d5147d0a is the banks rebaked, no code; c428bab3 the switching fix's pass; 0e5d74a9 reviewed inline, a stock group copied whole for the merge and a four-line filter


## Release order


## Collisions

- 0x0071AE70: stacks - the input dispatcher every mod with a control mid-hooks; FCSE stacks same-address hooks

