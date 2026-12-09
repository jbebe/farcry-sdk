# Wristwatch

Purpose: A watch worn on the left wrist that shows the game's time, raised on its own key, and able to fast-forward time.
Stage: unfinished

## Features

- [in progress] The stock watch at half size on Reuben's leather strap, sunk into the left wrist and worn at all times, the strap's one opening under the case and its radius 0.35 mm closer than first built - user 2026-12-08: strap, size and sink picked from renders; on Josip after the fit rounds, "it seems to be okay"
- [in progress] Worn on the inside of the wrist, as soldiers wear it: the watch and strap turned 180 degrees round the arm; the raised hold brings the forearm up from below, leaning in about 40 degrees, palm to the eye; the right hand the stock one carried over onto the worn watch (a right hand made for the hold was tried and stopped, user: "use the original right hand animation") - user 2026-12-09, hold P4b picked from renders; the one derived model kept; the model on the inner wrist, from renders: "the renders look very good"; in game "the watch and its position is good", but the carried-over right hand jerks: the left arm now brings the worn watch to the stock watch's place so the right hand stays stock - "The anim of the right hand is good"; next: the idle's loop seam on the left arm, then the right thumb and index onto the bezel
- [done] The strap shifted 3 mm toward the watch on Warren Clyde's, Marty's, Andre's, Frank's, Paul's and Xianyong's arms - user 2026-12-09 from in-game shots of every arm in the G3 idle (tmp\derived\wristwatch-study\g3\): "now perfect"
- [done] Its own seat per character, by the arm model worn: Josip's 4.8 mm lower (applied in game) and the arm Flora, Michele and Nasreen share 3.2 mm lower with a strap ring too small for it; Andre's cord and Frank's wristband lie under the strap - measured in model\fit.md; only Josip seen
- [in progress] Its hands show the game's time
- [in progress] A rebindable key, 6, raises the wrist to read it and puts the held item away; a toggle, and nothing at the wheel
- [in progress] Our own left-arm clips, the right hand's turning carried over from the stock clips onto the worn watch - user 2026-12-08: the elbow-out pose picked from renders; 2026-12-09: replaced by the hold from below for the inner wrist
- [in progress] The bed raises the same wrist view; the palm-held watch never shows
- [in progress] Fast-forward outdoors from the dial, a setting: once a safehouse is unlocked, on foot, where the map could be raised, with no enemies alerted; the player's own view, no heal and no autosave
- [in progress] While the clock runs fast, at a bed too, the AI ignores the player and nothing hurts them

## To validate

- steps a save past the first safe house, outdoors: the watch on the wrist with a gun in hand, the hands at the game's time; walk, sprint, heal, open a door, get into a car and out: the watch stays on the wrist and the strap out of the skin - seen on Josip only; the hands "I think they did"
- steps the same: 6 raises the wrist and puts the gun away, 6 lowers it and the gun comes back; 6 during a reload, a jam, aiming down the sights and sprinting; in water 6 does nothing - the raise and the dial seen; the lowering and the gun's return not reported
- steps the same: dial with A and D, confirm with E: the clock runs to the time chosen, the watch lowers, the gun returns; Esc and F5 do nothing during the run, and F5 with the watch raised does nothing; the hands and the bezel turn - the bezel turned ("the bezel now works") before the clean-up took out the pose hooks, to be seen again; the skip not reported
- steps the same, mercs near but unaware: a 2 h skip; they do not notice or hurt you, and act normally afterwards; again with Combat Overhaul installed - nothing
- steps the same: Esc > save with the watch raised, then load it: the gun, the controls and 6 work - nothing
- steps the same, with an objective running: a skip, then the controls and the pause menu work - nothing
- steps a safe house: 6 inside it; then the bed: the same wrist view, the bezel turning with A and D, no watch in the palm; the sleep heals and saves as stock - nothing
- steps a save made with the mod: load it without the mod, and a save made without it loaded with the mod - nothing
- steps each character, at least Warren Clyde, Flora, Andre and Marty: the watch sits on the wrist, the strap round it - Josip only
- steps with Inventory, Aiming and Third Person Overhaul installed: 6 with a second gun, with the notebook open and mid-lean; the outside view shows the watch on the body - nothing


## Approvals

- played: 0470190e 2026-12-09 - "everything works now" (the watch on the inner wrist, the hold from below, the stock right hand with the thumb and index on the bezel, the idle's seam; on Josip)


## Checks

- reach: 4971ec13 2026-12-08 - since f44434dd
- simplify: 75823bfa 2026-12-08 - since f44434dd; the pose hooks taken out, to be confirmed in game with the hands and bezel


## Release order


## Collisions

- 0x0071AE70: stacks - the input dispatcher every mod with a control mid-hooks; FCSE stacks same-address hooks

