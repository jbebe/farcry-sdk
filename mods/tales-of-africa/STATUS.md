# Tales of Africa

Purpose: A missions mod: visual storytelling, and small missions or riddles the player finds and solves for a weapon or diamonds.
Stage: on hold

## Features

- [done] A note, a photo and a cassette in world 1 by the boombox, read and played in Inventory Overhaul's notebook - user: "it all works"
- [done] An oil can item by the table, its description from the string table - user: "it all works"
- [on hold] Tales as vignettes: a scene plus a paper - proposal picks pending
- [on hold] Trails and riddles: a paper points to a stash at another place, data only - proposal picks pending
- [on hold] Scripted missions in Domino - proposal picks pending; unproven, later
- [on hold] The first three tales, at the 13 story-ready sites - proposal picks pending #13
- [on hold] The photo's REGION cut to the notebook's square picture slot - it still crops to 3:2

## Approvals

## Checks

## Release order

- after inventory-overhaul-1.0.0
- with an Inventory Overhaul release that drops its example papers

## Collisions

- inventory-overhaul: merged by JackAll, no shared field - both edit hud.mgb; this mod adds its own pictures, materials and exports to Inventory Overhaul's `a_io_paper_pictures`, and every name both ship is identical
- dialog-system: merged by JackAll, no shared field - both edit hud.mgb; each adds its own areas and exports, Dialog System its list of answers to the page #F2CDBA4C, and JackAll pairs elements by name (merge build in copy 3, 2026-11-24)
- weapon-customization: merged by JackAll, no shared field - both edit hud.mgb; Weapon Customization adds two images to the ammo group's a_ammo_bullet_fade and three exports, this mod its pictures and exports, and JackAll pairs them by name (user 2026-12-15)
