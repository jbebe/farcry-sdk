# Dialog System

Purpose: Conversations with NPCs for new missions: voiced lines with lip motion and subtitles, and the player's answers picked from a list, written as Python data tables and built into Domino graphs.
Stage: active

## Features

- [done] Lua functions for Domino from an FCSE plugin (DS_Version, DS_Begin, DS_Choose, DS_End, DS_Bank), called back by request id
- [done] Conversation mode: the view held on the NPC, an input map of its own, the mouse and wheel moving the highlight, the left click picking; the player let go at the pick once no answer can follow, the NPC talking on
- [done] Voiced lines through the game's own bark path: a voice bank per dialog on a mission no retail bank uses, streamed lines as loud and as far-carrying as the mercenaries' chatter, subtitles shown by the engine, the NPC's gesture and head turned to the player
- [done] DS_Bank: a mod's bank put on the bark manager's list at runtime, so no mod ships SPBarkData.banklist
- [done] Domino nodes DS Conversation, DS Say, DS Choice, DS GiveDiamonds, with reflection headers for JackAll's Domino view
- [done] Generator: a dialog's Python data table to a BlackBox-shaped graph, the voice bank (.bank, .spk, .pfe, .sbao) and the strings, clean under jackall-cli domino check
- [done] Lip motion generated from each line's loudness, a syllable at a time
- [done] The list of answers on the HUD in the subtitle's font and place, the highlighted answer white over a gun stain stretched to it; Goodbye in every language, or a leaving answer the dialog words its own way (goodbye_text)
- [new] The gun lowered while talking
- [new] Breaking off the conversation when the player or the NPC is hurt
- [new] Flags in Globals to set and test from a dialog (set, if)
- [new] More than 27 lines in a dialog, split over two banks
- [new] Lip motion from phonemes instead of loudness

## To validate

- On the shared Dunia bindings a conversation runs as before: the seller turns to the player, speaks with subtitles, and the answers list works - fc2drive on GOG with Bus Stop: subtitle, the list, the wheel down to "I changed my mind", the pick and the view back
- Talk to the Bus Stop seller at Pala: voice, subtitle, gesture and lips, as easy to hear as the mercenaries' chatter, then the list of answers - the mouse and the wheel move the stain, a click picks; "I changed my mind" or a stop gives the view back at the click while he talks on - fc2drive only

## Approvals

## Checks

## Release order

## Collisions

- aiming-overhaul: merged by JackAll, no shared field - both edit hud.mgb's area #F2CDBA4C; this mod adds its own element there, Aiming Overhaul only hides the red flash's placing, and JackAll pairs elements by name
- inventory-overhaul: merged by JackAll, no shared field - both edit hud.mgb; each adds its own areas and exports, Dialog System its list of answers to the page #F2CDBA4C, and JackAll pairs elements by name (merge build in copy 3, 2026-11-24)
- tales-of-africa: merged by JackAll, no shared field - both edit hud.mgb; each adds its own areas and exports, Dialog System its list of answers to the page #F2CDBA4C, and JackAll pairs elements by name (merge build in copy 3, 2026-11-24)
- weapon-customization: merged by JackAll, no shared field - both edit hud.mgb; Weapon Customization adds two images to the ammo group's a_ammo_bullet_fade and three exports, this mod its own areas and exports, and JackAll pairs them by name (user 2026-12-15)
- 0x0065AEA0: stacks - CXGame::Update, which Flashlight and Dialog System hook for their per-frame work; FCSE stacks same-address hooks
- 0x0071AE70: stacks - the input dispatcher every mod with a control mid-hooks; FCSE stacks same-address hooks
