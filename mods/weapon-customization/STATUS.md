# Weapon Customization

Purpose: Attachments and fire modes for the player's guns: suppressor, laser, sights, unfolded stocks, chosen on one key
Stage: active

## Features

- [done] A Weapon customization key, B by default and rebindable; a tap cycles the fire mode of the gun in hand with the gun's own empty-chamber click, per gun type, kept in the save: AK47, FN FAL, G3KA4, MP5, USAS12, Uzi and MAC10 auto or semi, M16 burst or semi - user 2026-12-13: "the semi-fullauto works nicely with the sound for the switch too"
- [in progress] An accessory selector, opened by holding the key for two seconds on a gun that takes something, that reads the keyboard's 1 to 3 and keeps the weapon slots shut until the key, aiming, firing, sprinting, reloading or a gun switch closes it; using something (a car among them), healing, a grenade or a gadget closes it and goes ahead; it tells Aiming Overhaul when it opens and closes, and the gun comes up held across the view, its left side and top toward the eye, while it is open - seen in game (fc2drive)
- [in progress] A suppressor: fitted with key 1 in the selector on the AK47, FN FAL, G3KA4, M16, Uzi, MAC10 and M1903, kept in the save, with the MP5 SD's sound (the 6P9's on the M1903) and the flash at the can's end; the can slides back over the gun's flash hider or bare barrel to its front sight, nut or nosecap, the rifles' can the DLC silenced shotgun's shape in black, 4.8 × 25 cm, the Uzi's and MAC-10's Far Cry 3's tube (the user 2026-12-14: the FAL's hider showed in front of the can; then "it looks very small on the rifles", a rifle can for the rifles and a pistol can for the pistols, the shotgun's as the reference, painted black) - the fit seen on all seven in the selector's pose (fc2drive), the shotgun can not yet seen in game - user 2026-12-13: "now it work and the silencers are placed nicely"
- [in progress] A laser: fitted with key 2 in the selector on the AK-47, FN FAL, G3KA4, AR-16, MP5, Uzi, MAC-10, M249, PKM, SPAS-12, USAS-12 and Ithaca 37 (user 2026-12-14: every gun weighed; the PKM and Ithaca added; no weapon light), and on the trigger guard of the Desert Eagle and Star .45 (user 2026-12-14: pistols, a laser only, no can as the 6P9 is the suppressed pistol), kept in the save; the plugin shows the part and hands Aiming Overhaul the emitter, which draws the dot and shoots along the barrel
- [in progress] Sights: key 3 in the selector steps a gun through its sights (Dragunov: irons or its PSO; AR-16: irons, holo or its scope; AK-47: irons, holo or the Dragunov's PSO-1 on a side rail; FN FAL, G3KA4, M249: irons, holo or the AR-16's scope; MP5, SPAS-12, USAS-12, Ithaca 37: irons or holo; PKM: irons or holo over the bore on a rail on its feed cover, lifting with the cover on a reload, no scope (user 2026-12-14: not beside the cover); by what a mercenary could have fitted in 2008, the user's pick 2026-12-14), kept in the save per gun type, with the eye, field of view and Aiming Overhaul's keys set for each
- [in progress] Unfolded stocks: the SPAS-12's stock open on the player's guns and folded on every other gun and pickup
- [new] The AR-16's rear sight: an aperture of our own at the back of the carry handle, as the gun's model has none where its scope sat - user 2026-12-15: down the AR-16's irons only the front sight at the barrel's end shows, nothing where the eye is
- [new] No key of its own: the fire mode on a 1 s hold of reload (a tap reloads on release; guns without modes as before), the selector on a press of use with nothing in reach and closed by use again, and while the selector is up the game's floating tutorial hint at the top centre names only the keys the gun takes ("Key 2: laser  Key 3: optics"), gone when it closes (user 2026-12-15: the game's own hint, no new layout or position)

## To validate

- Test range at night, a laser on the Desert Eagle and the Star .45: the module under the frame ahead of the trigger guard, clear of the trigger finger and the slide as it fires, the dot where the barrel points - module and dot seen (fc2drive), firing not tried

- Test range, any gun that takes something: hold B for 2 s: the gun comes up across the view, its left side and top showing; 1, 2 and 3 change the suppressor, laser and sight visibly and switch no gun; B, aim, fire, sprint or reload lowers it and no shot leaves; using something, a heal, a grenade or the map closes it and still happens; with the Makarov or the machete nothing opens, with the Desert Eagle and Star .45 only key 2 does anything - the pose, 1 to 3, the use key and a Makarov opening nothing seen (fc2drive), aim and fire closing it seen by the user
- Test range, M16: a tap gives semi, again the stock three-round burst; a gold or persistent variant counts as its base - not tried
- Test range, a can on the AK-47 and the others: the MP5 SD's sound in auto and semi, the 6P9's on the M1903, a soldier's AK-47 still loud; with Sound Overhaul the MP5's single shot on every round, no loop, and no "sounds of ... could not be found" in fcse.log - not tried
- Test range, a can fitted: the flash at the can's end, in first person and in Third Person's view - the flash seen with the can on at night (fc2drive); where it sits against the can's end is too small a shift to tell from the hip, left for the eye
- Test range, key 3 on each gun: Dragunov irons on the rear and front post with the AK-47's field of view, then its PSO; AR-16 irons through the carry handle's ring, the holo, its own scope; AK-47 irons, holo, then the PSO-1 on its side rail at the Dragunov's field of view, its reticle unlit, the eye behind its lens; FN FAL, G3KA4, M249 irons, holo, then the AR-16's scope at the M16's field of view, the gun in view and the zoomed view in its glass, gone again on lowering or changing sight; MP5, SPAS-12, USAS-12, Ithaca 37 irons, holo; PKM irons, then the holo on its feed cover, lifting with the cover on a reload and back on the line after; the AK's PSO, the MP5's two sights and the PKM's and Ithaca's holo seen (fc2drive); the Dragunov's and AR-16's irons tilted to their line - all seen (fc2drive) on the AK-47, M249, MP5, SPAS-12, AR-16 and Dragunov, not played
- Test range, key 2 on each gun that takes it: the tube on the left of the handguard with the fitting sound; the dot where the barrel points; shots along the barrel with a can and each sight; off, as before; the Ithaca's clear of the fore-end as it pumps - dot and beam seen at night (fc2drive), on the PKM and Ithaca too
- Test range, a SPAS-12: its stock unfolded in hand and slung (Third Person); a soldier's and one on the ground folded - unfolded in hand seen in the inspect pose (fc2drive); slung, a soldier's and one on the ground not tried
- World 1 and world 2: a soldier's gun, a dropped one and the shop's AK-47, SPAS-12 and Dragunov show no can, holo, scope or laser, the SPAS-12's stock folded - on the test range a soldier's FN FAL or G3 and a dropped AK-47 seen stock beside the player's fitted AK-47 (fc2drive); the worlds, the shop and a SPAS-12 not tried
- Quicksave with semi, a can, the holo and the laser on the AK-47, change all four, quickload: the saved setup is back on the gun in hand and on a slung one; putting the gun away and drawing it keeps it - the can and the sight seen back on the gun in hand (fc2drive), the mode, the laser and a slung gun not tried
- A save made without the mod loads with it: every gun as stock until changed - not tried
- B on a mounted gun, in a car, with the watch raised and in the tutorial's safe mode: nothing sticks afterwards, the gun fires and aims - not tried
- With Inventory Overhaul, an AK-47 and a gold AK-47: a can fitted on one shows on the other once it is drawn - not tried

## Approvals

## Checks

- simplify: 67a4f6c2 2026-12-14 - since da4b8b61 (the cross-mod M16 scope numbers, Aiming Overhaul reading these keys directly, the sight lists as data, a root-bone resolver and the thread_local reach kept as they are)
- reach: e004c6d6 2026-12-14 - since da4b8b61

## Release order

## Collisions

- 0x0071AE70: stacks - the input dispatcher every mod with a control mid-hooks; FCSE stacks same-address hooks
- 0x0065AEA0: stacks - CXGame::Update, which every mod with per-frame work hooks; FCSE stacks same-address hooks
- 0x00658AF0: stacks - CXGame::UnloadWorld, which Combat Overhaul, Map Overhaul and Wristwatch hook too, each only to drop its own state before the original runs; FCSE stacks same-address hooks
- inventory-overhaul: stacks - the number-key signals are swallowed in the dispatcher before the gun slots read them, while the selector is open
- aiming-overhaul: merged by JackAll, no shared field - both edit the guns' entity-library archetypes; this mod only adds model parts to their graphic component and baked descriptor
- combat-overhaul: merged by JackAll, no shared field - both edit the guns' entity-library archetypes; this mod only adds model parts to their graphic component and baked descriptor
