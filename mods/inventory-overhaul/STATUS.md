# Inventory Overhaul

Purpose: Two guns of any class, and a notebook held in both hands in real time on Tab for everything else the player carries and reads.
Stage: active

## Features

- [done] Two guns of any class, A on key 3 and B on key 2; a gun picked up with two carried replaces the one in hand - user: "works perfectly"; #51 keys and an old save's primary in A verified 2026-11-12
- [done] The mouse wheel through the machete, gun A and gun B, whatever their class - user 2026-11-19: machete, A, B and back work in game
- [done] The HUD's swap icon shows the gun a pickup replaces, and again when the other gun is drawn - user 2026-11-19: it shows the gun in hand and changes when the other is drawn; with a slot empty, verified by the user 2026-11-19
- [done] Picked-up gun comes to hand, but where the game puts guns away and locks the inventory (safe houses, headquarters) none is drawn, by a pickup, the keys or the wheel - user 2026-11-17: "it all works flawlessly"; the locked inventory, user 2026-11-28: "if you pick up a weapon somewhere where guns are disabled, don't show them in the player's hand"; works, user 2026-11-28: "gun picked up safezone fixed"; the keys and the wheel there too, and the notebook beside Map Overhaul's map, user 2026-11-30: "all works good for inventory mod"
- [done] Items: stowed guns keep their wear and loaded rounds, four guns in all with the slots; other items by id and count
- [done] Notebook on Tab, given with the map, held in both hands, its right page bending with the hands - user: "it works in all situations"; first opens on gun A, verified 2026-11-12; hidden while put away, where the game hangs it on the body and a malaria pill's animation showed it in the chest (Nexus report, 2026-12-03); not reproduced with the build before it, alone or with Third Person, user 2026-12-04: "hiding it when its away is a good recipe, lets include it in the releasable version"
- [done] The page drawn onto the paper through the engine's texture binders and device, with no Direct3D hooks, so it works under dgVoodoo and DLSS injectors - pages and a resize match the old build (fc2drive); user 2026-11-14: "they work alright" #63
- [done] Items page: guns A and B, Items with the diamonds, the belt with its counts; the wheel moves the selection
- [done] Post-it for the selected row: picture, name, condition word, ammo, upgrade icons, ratings - user 2026-11-17: "it all works flawlessly"; #52 every gun's post-it, DLC and rusty guns included, verified 2026-11-12
- [done] Condition word from the gun's reliability as a share of its MaxReliability - fc2drive: new, used, worn, worn, failing at 100, 70, 45, 30, 10 %; carried and stowed verified 2026-11-12
- [done] Left mouse uses the selected row: stows gun A or B, heals on the syrettes - user-confirmed
- [done] Context menu on a stowed gun: To slot A, To slot B - user: "it fully works"
- [done] X drops the gun in hand, or the notebook's selected row, on a new Drop control - stowed gun and item drop seen by fc2drive; #49 a dropped gun lands on its side, verified 2026-11-12
- [done] Docs page: other mods' notes, photos and cassettes, the Jackal and Predecessor tapes, played with a click - user: "it works!"
- [done] Paper reader: a note or photo read whole over the right page, the wheel turning its sheets - user: "everything looks good"
- [done] Handwriting (Caveat Bold) only on the paper being read - user 2026-11-17: "it all works flawlessly"
- [done] Missions page: reputation, the current job with its objectives and the Underground's - user 2026-11-17: "it all works flawlessly"
- [done] Buddies page: active buddies first, then the others, the missing and the dead faded
- [done] R turns the page with the pause menu's own flip at twice the speed, half its sound - user 2026-11-17: "it all works flawlessly"
- [done] Pause menu without Resume, Journal, Buddies and the tapes, its main page as the game-over dialog; Upgrades stays
- [done] Other mods' notes, photos, cassettes and items known by a naming convention - user: "it all works"
- [done] Example note, photo and cassette on the Docs page until Tales of Africa ships, never saved - the user heard the cassette
- [done] Test window in DevTools' overlay: Stow, Take, Give, Discard, Fill, +1 diamond
- [done] INVENTORY_OVERHAUL_FILL and the Lua start variable removed: tests press the test window's Give and Fill through the channel `inventoryoverhaul`, with DevTools' remote `send`
- [done] Malaria on the pills' post-it, the pause menu Journal's words for the level - user 2026-11-17: "it all works flawlessly"
- [done] Camo Suit in Items once bought, with the shop's name and description - user 2026-11-17: "it all works flawlessly"
- [done] The two sound banks on ids of their own, 00fe0000 and 00fe0001: their old records 0x00FD0001-0x00FD0004 were also in Vehicle Overhaul's 00fd0000.spk, and a shared id crashed the game in Sound Overhaul's echo work - user: "changes in instance 3 are verified"
- [done] A gun picked up from the ground or the armory's wall: with A and B empty, into A; with one empty, into the empty one; with both full, or four guns in all, it replaces the slot in hand, else A; the replaced gun falls at the player's feet - user 2026-11-17: "it all works flawlessly"
- [done] A gun on the ground picked up with the gun in hand jammed: the game's own CPickup::CheckPickable refused it, now let through for gun pickups only - fc2drive: a jammed AK-47 swapped for a new one, the swap icon shown; the user's reload case is the bolt cycle, a game issue for UFCP; user 2026-11-20: works #79
- [postponed] Safe-house weapon crates as the game has them: with two guns of other classes carried, the crate's gun is dropped at the player's feet - found in RE, not seen in game; user 2026-11-18: "its for a later release"
- [done] Notebook usable in the armory and other rooms without guns: Tab, the wheel, the left mouse button and X bound in the briefing action map they use; there X stays X when Drop is rebound - user 2026-11-17: "it all works flawlessly"
- [done] The notebook's page is hidden in the HUD package and shown by the plugin, so it never lies over the screen where the plugin is not running - players 2026-12-30: every page stuck over the whole screen, the game unplayable; seen under fc2drive with the layer and no plugin, and with a hook placed ahead of 1.1.2's on the signal dispatcher, whose log line a player quoted; with the fix the screen is clear without the plugin and the notebook opens with it, also beside the released Aiming Overhaul, Flashlight, Map Overhaul, Third Person, Weapon Customization and Wristwatch; not played by the user
- [on hold] Notebook's gadget slot as data: an Item with category unused1 and slot 2 in the WeaponsService GadgetCategories of gamemodesconfig.xml, in place of the LoadCategorySlots hook - cheaper-route sweep 2026-12-09, load path verified in code
- [postponed] Box page at the crates: the bought guns as a catalogue and stored things, one shared box #6 - not yet
- [postponed] One fetch mission - design log step 9
- [postponed] Diamonds, food, pills and ammo as items - later, once decided
- [postponed] Notebook in vehicles - on foot only for now
- [postponed] Notebook labels and gun names in the player's language - English in every language for now
- [postponed] Paper grain on the pages - the user called it "awful"; to be retried later
- [scrapped] Weight and carrying capacity - tried and dropped 2026-10-26
- [scrapped] Key legend on the notebook - user: "we dont need it"; never re-propose
- [scrapped] Record/stats page - numbers about the player stay out of the notebook
- [scrapped] Upgrades in the notebook - stays in the pause menu for other players
- [scrapped] Story synopses from the pause menu's Journal - dropped by the user
- [scrapped] Notebook on DirectX 10 - the user does not care; never spend time on it

## To validate

- Tab opens and closes the notebook, and nothing of it is on the screen while it is away - fc2drive only
- Beside FC2JackalFix V2: Tab opens the notebook and its page sits on the paper - read from its source only: it rewrites the bytes 1.1.2 looked for, which the new search skips; no run was made with it

## Approvals

- played: 33965adb 2026-11-19 - "IO is verified by all aspects"; "they are all ready by me, the tester"
- played: 9c9a8ac3 2026-11-20 - "I verified it all" (#78-#81 and the head-hit punch), counted as played by the user
- page text: 046e36c7 2026-11-17 - "I approve it"
- page text: 567e6885 2026-11-30 - the requirement line for JackAll 1.10.0 or the Vortex extension 0.8.1: "yes"
- page text: 4c12babf 2026-12-04 - after the Nexus page rewrites: "I approve it all"
- played: 567e6885 2026-11-30 - the safe house's keys, wheel and pickup, and the notebook beside Map Overhaul's map: "all works good for inventory mod"
- played: 6df6e007 2026-12-04 - with the notebook hidden while put away: "IO has player approval"
- played: 1044d2d4 2026-12-04 - the logs cut to failures, the game test passing 8 of 8: the approval holds, "a"

## Checks

- simplify: 7618ce9c 2026-12-30 - since inventory-overhaul-1.1.2, read by the main session: the signal dispatcher and the wallet through the shared bindings, each taking code out, and one attribute in the HUD's build; nothing to simplify; before it, 656a9ff5 2026-12-04 - since inventory-overhaul-1.1.1, the notebook's hide run at 53b0c279 and the logs cut to failures at 3f3c2bbd; the hide: Show takes the equipment read once, CEntity::Lock typed as jobs' and story's, its third binding left; the logs: nothing to change, the pause menu's panel count tested twice and the page's first-write guard left as they are
- reach: 7618ce9c 2026-12-30 - since inventory-overhaul-1.1.2 the page hidden in the package, read by the main session: a HUD loaded anew (a load, the bus) is set by the frame that finds it, open or away; on DirectX 10 the page is still drawn over the screen while the notebook is open, as before; the pause menu's pages are another package; one situation added to the catalog (the layer without its plugin); the shared dispatcher lookup played by the user 2026-12-13; before it, 656a9ff5 2026-12-04 - since 82aa8fbb ; 967675ff on run at 53b0c279 and at 3f3c2bbd, the rest by the reach at 567e6885; a gadget put away stays shown added to the catalog; the pill, a car and a save were on the card, which the user closed 2026-12-04; the logs reach nothing, FCSE still logs the plugin's load

## Release order

- after fcse-1.5.0
- after jackall-1.10.0
- after vortex-0.8.1

## Collisions

- 0x00099E90: stacks - CPickupWeapon::Pick, which this mod hooks for its two guns and Weapon Customization for the armory's bare guns, each calling the original; FCSE stacks same-address hooks
- DevTools: fixed by FCSE hook stacking - both hook the entry of the pause service's signal listener
- flashlight: fixed by 98535d3c - its light fell on none of the notebook's pages
- map-overhaul: fixed by 137373d1 and 9e951c86, and by building the notebook without its layer - its patterns start past this mod's hooks on the pause listener and the map's Update; the notebook copies the map's banks from the install, which its layer remakes
- tales-of-africa: merged by JackAll, no shared field - both edit hud.mgb; Tales of Africa adds its own pictures, materials and exports to this mod's `a_io_paper_pictures`, and every name both ship is identical
- 0x0071AE70: stacks - the input dispatcher every mod with a control mid-hooks; FCSE stacks same-address hooks
- 0x00422510: stacks - the engine device's EndScene, which Sky, Aiming, Vehicle and Inventory Overhaul, Third Person and DevTools hook; FCSE chains them
- 0x00422630: stacks - the engine device's Reset, which Aiming, Vehicle and Inventory Overhaul and DevTools hook; FCSE chains them
- aiming-overhaul: merged by JackAll, no shared field - both edit hud.mgb's area #F2CDBA4C; this mod adds its own element there, Aiming Overhaul only hides the red flash's placing, and JackAll pairs elements by name
- dialog-system: merged by JackAll, no shared field - both edit hud.mgb; each adds its own areas and exports, Dialog System its list of answers to the page #F2CDBA4C, and JackAll pairs elements by name (merge build in copy 3, 2026-11-24)
