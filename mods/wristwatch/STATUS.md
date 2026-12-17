# Wristwatch

Purpose: A watch worn on the left wrist that shows the game's time, raised on its own key, and able to fast-forward time.
Stage: unfinished

## Features

- [done] The stock watch at half size on Reuben's leather strap, sunk into the wrist and worn at all times, the strap's one opening under the case - user 2026-12-08: strap, size and sink picked from renders; 2026-12-09 in game: "the watch and its position is good"
- [done] The watch without its hang loop, a watch shape only - user 2026-12-09: "perfect"
- [done] Worn on the inside of the wrist, as soldiers wear it: the watch and strap turned 180 degrees round the arm, 12 o'clock toward the thumb; the one derived model kept - user 2026-12-09: "the renders look very good", in game "the watch and its position is good"
- [done] The strap shifted 3 mm toward the watch on Warren Clyde's, Marty's, Andre's, Frank's, Paul's and Xianyong's arms - user 2026-12-09 from in-game shots of every arm in the G3 idle (tmp\derived\wristwatch-study\g3\): "now perfect"
- [done] Its own seat per character, by the arm model worn, measured on the inside of the wrist (model\fit.md): the base fit for nine arms, the arm Flora, Michele and Nasreen share 5.9 mm out; every arm seen in game in the G3 idle (tmp\derived\wristwatch-study\g3\) - user 2026-12-09: six needed the strap shift above, the rest as they are
- [done] Its hands show the game's time - user 2026-12-10: all five that were in progress work
- [done] A rebindable key, 6, raises the wrist to read it and puts the held item away, a gun or a gadget such as the map; a toggle, and a weapon's or the map's key puts the watch away for that item, as between any two held items; Esc opens the pause menu, at a bed it ends the dial as in the stock game; nothing at the wheel - user 2026-12-10: "doesn't work like the other equipments like map and weapons", "esc should not cancel the watch view, it should bring up the pause menu"; then "now it works alright"
- [done] The arm clips: the left arm brings the worn watch to where the stock watch is held, raised from below with the palm to the eye, its idle looping without a seam; the right arm the game's own, only its thumb and index closed onto the worn bezel (a carried-over right hand jerked in game, one made for the hold was stopped) - user 2026-12-09: "The anim of the right hand is good", then "everything works now"
- [done] The bed raises the same wrist view; the palm-held watch never shows - user 2026-12-10: all five that were in progress work
- [done] Fast-forward outdoors from the dial, a setting: once a safehouse is unlocked, on foot, where the map could be raised, with no enemies alerted; the player's own view, no heal and no autosave - user 2026-12-10: all five that were in progress work
- [done] While the clock runs fast, at a bed too, the AI ignores the player and nothing hurts them - user 2026-12-10: all five that were in progress work

## To validate

- World 1 save with a safe house unlocked: raise the watch so its dial shows, Esc, load a save from the pause menu; after the load you can walk and look

## Approvals

- played: 6cef0eb3 2026-12-13 - "all works" (the Watch key with Flashlight and Inventory Overhaul on copy #1, after "I verified it and now it works nicely" for the save fix)
- page text: 578d9d68 2026-12-10 - nexus-description.bbcode, nexus-summary.txt and README-release.md with the limits said as what you cannot do, in Reading the watch: approved


## Checks

- reach: 94a7cede 2026-12-17 - since df717f91 (wristwatch-1.0.0); the stuck-controls fix reviewed over ae2bfdcd..94a7cede, the commits after a0b204f0 before it touch STATUS.md only
- simplify: 94a7cede 2026-12-17 - since wristwatch-1.0.0; the stuck-controls fix's pass (54b610ac), and the pop moved into Clear by the reach pass reviewed inline


## Release order


## Collisions

- flashlight: fixed by 775ef8f0 - Wristwatch searched for the signal dispatcher by the bytes Flashlight's mid-hook rewrites, and Flashlight loads first; it finds it through Dunia::GameSignalDispatch, which leaves those bytes wildcarded

- 0x0071AE70: stacks - the input dispatcher every mod with a control mid-hooks; FCSE stacks same-address hooks
- UFCP: merged by JackAll, no shared field - both add states to weapons.gosm.xml's AllowWeaponSwitch; UFCP the two Preparing_Weapon states, Wristwatch the watch's idle

