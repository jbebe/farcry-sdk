# Inventory Overhaul

Two guns of any class, and a notebook, opened with Tab and used in real time, for everything else
the player carries. The design is [the inventory design log](../../docs/docs/design/inventory.md);
this is an FCSE plugin, built in the log's steps.

| Step | What it does | Status |
|---|---|---|
| 1. Two guns | gun 1 on key 3, gun 2 on key 2, of any class; a third gun replaces the one in hand | works in game |
| 2. Items | guns stowed outside the two slots, at most four guns in all with theirs, and any other item by id and count; a test window in DevTools' overlay; X drops the gun in hand, or the notebook's selected row | works in game; X seen dropping guns A and B, a stowed gun and an item, by `tools/fc2drive/scenarios/inventory.py` |
| 3. The notebook on Tab | a gadget of its own beside the map, given with it, on a new Notebook control: two bent pages held in both hands, the right one bending as the hands move | works in game |
| 4. The Items page | the mockup's spread as a Magma page drawn onto the notebook's pages: Weapons, Items with the diamonds, the belt with its counts, the wheel moving along them, and a post-it with the selected row's details and upgrades | seen in game, a long Items list included; a bought upgrade not seen yet |
| 6. Docs, Missions, Buddies | R turns the page; notes and photos, read whole with LMB, the Jackal and Predecessor tapes found and other mods' cassettes, the reputation and the current job, and the buddies met, in the game's words; the pause menu without those pages or its job panel | seen in game in world 2; another mod's note, photo and cassette read, viewed and played, clicks included |
| 7. Papers in the world | another mod's notes, photos and cassettes, known by convention; picking one up puts it in Items, so Docs shows it | seen in game with [Tales of Africa](../tales-of-africa/README.md)'s |

## Two guns

The engine keeps its weapon classes, so the box, the scripts and the HUD still see a primary, a
secondary and a special. What changes is the player's inventory (`InventoryOverhaul.dll`,
`src/two_guns.cpp`):

| Engine call | What the plugin does |
|---|---|
| `AddWeapon` | puts a gun picked up in gun 1 when both slots are empty and in the empty one when one is. With two carried, or with four in all counting Items' guns, it drops the one in hand first, else gun 1, and the new gun takes its slot; with none carried and four in Items it drops the new one. The slot is kept on the gun as the entity data `InventoryOverhaul.Slot`. Loading a save adds its guns here too, and drops none |
| the state machine's select-class actions, `SelectWeapon` | key 3 draws gun 1 and key 2 gun 2, whatever their class; key 4 draws nothing; the machete is unchanged. Other callers of `SelectWeapon` still select by class |
| `SelectNextWeapon`, `SelectPreviousWeapon` | the wheel steps through the machete, gun 1 and gun 2 in that order, whatever their class; the game's own order is by class, so it reached only one gun of a class |
| `GetWeaponFromCategory`, inside the player's `CPickupWeapon::PrePickup` and `Pick` | finds no gun, so a pickup, from the ground or the armory's wall, replaces nothing of its own class and `AddWeapon` makes room; the gun picked up is then drawn |
| `GetWeaponFromCategory`, inside the HUD's `CFCXMainHudUI::SelectSwitchGizmoIcons` for a gun on the ground | finds the gun `AddWeapon` would drop, so the swap icon shows it, or nothing while a slot is free. The HUD chooses the icons only when what is aimed at changes, so `UpdateSwitchGizmo` chooses them again when that gun changes, as when the other gun is drawn |
| `CWeapon::IsJammed`, inside `CPickupWeapon::CheckPickable` | says the gun in hand is not jammed, so a gun on the ground can be picked up with a jammed one in hand, which it replaces; the game refuses that pickup, prompt and all, until the jam is cleared. Other pickups, ammo among them, still wait for the jam |

Two guns of the same model share an item id, by which the engine draws them, so the later one is
given an id of its own. Every decision is logged to `bin\fcse.log`.

A loading save adds its guns before the save's own data on them comes back, and that data replaces
any slot given meanwhile. So guns added any way but a pickup are placed later, the first time
`CInventoryViewPawn::GetEquippedWeapon` is asked for the player's gun, which the HUD does every
frame; a number key that finds no gun in its slot places them too. Every gun without a slot then
takes the key its class had in the game where it is free: the primary's 3 (gun 1), the secondary's
2 (gun 2), else the free one. A save from before the mod carries up to three guns; the one left
without a slot, the special-class gun, is dropped at the player's feet, and if it was in hand gun 1
is drawn. A scripted draw of the secondary class, if the game has one, goes through the same
action as key 2 and draws gun 2.

## Items

Items is what the player carries outside the two slots (`src/items.cpp`). It is one string of
entity data on the player's entity, `InventoryOverhaul.Items`, so it is saved with the game: a line
per record, `gun <archetype> <wear> <rounds>` or `item <id> <count>`.

A stowed gun leaves the game and becomes a record. Stowing is the engine's own drop
(`DropWeapon`) with its `CanSpawnPickup` question answered no, so nothing lands on the ground.
Taking it out makes a new gun of that archetype with the inventory's `AddWeaponByName`, then puts
back its wear and loaded rounds; with two guns carried, the one in hand takes its place in Items.
The gun in hand keeps its magazine in `AmmoInClip`, a holstered one in `RememberedAmmoInClip`,
which it loads when drawn; a gun taken out is given the latter, as a gun made from a pickup is. With
nothing left in hand, the gun is drawn with the immediate select a pickup uses.

The player's diamonds are a row of Items too, read straight from the wallet (`CEconomyComponent`,
`DiamondCount`); they cannot be dropped. So is the camo suit once the wallet lists `camo suit` as
bought, with the shop's name and description on its post-it; it cannot be dropped either.

X, a new Drop control (`drop_item`, named with the game's own `TOOLCONTROL_DROP` in each
language), drops the gun in hand, and the other gun is drawn. With the notebook out it drops the
Items page's selected row instead: gun A or B, or a stowed gun, made again with its wear and
rounds and dropped as a pickup; or one of an item, which is thrown away. The machete, the diamonds,
the belt and the Docs page's rows stay.
The engine adds no gun of a model already carried, which it tells by item id, so the carried
guns of that model have their ids turned aside for the call. Spare ammo is one pool per ammo type
and stays with the player, and upgrades are the player's, not the gun's, so nothing else is lost.

Until the notebook can use its rows, a window in DevTools' overlay (Home) shows both slots and
Items, with Stow, Take, Give and Discard, and +1 on the diamonds, which runs `#Game:AddDiamonds(1)`.
Fill gives the mockup's long Items list, two stowed guns and eight items, to see Items scroll, and
the other pages' test data. A scripted test presses Give and Fill through FCSE's channel
`inventoryoverhaul`, with `give <id>` or `fill`, which fc2drive sends with DevTools' `send`.
Its buttons are carried out on the game thread, the next time the HUD asks for the player's gun. An
item's id has no spaces, so the page shows its underscores as spaces.

## The notebook

The notebook is a gadget of its own, `gadgets.Equipped.Notebook`, in the spare gadget category
`unused1` beside the map (`src/notebook.cpp`). It is the map's archetype with the notebook's model,
its own arms and no GPS. The plugin gives it to the player once they carry the map, with the
inventory's `AddGadget`, looking again whenever the inventory changes, so a save from before the mod
gets one too. A gadget category needs a slot in `gamemodesconfig.xml`'s `GadgetCategories` to be
taken out; the plugin adds `unused1`'s to the weapons service's map after
`CFCXWeaponsService::LoadCategorySlots` fills it, so the file itself is left alone.

A new control, **Notebook** (Tab, rebindable in Options > Controls), sends `toggle_notebook`; the
plugin passes it on as the map key's `toggle_gadget` and remembers it came from Tab. The map key's
action, `CGOStateEventInventory::ToggleGadget`, then runs with the notebook's category in place of
the map's, so the notebook comes out, switches with the map and goes away exactly as the map does.
`CGadgetMapStrategy::OnEquip` and `OnUnequip`, which both gadgets run, say when the notebook is out.
The terminal hands each signal to its listeners in turn, the same signal to each, and the pause
service's listener comes before the player's; the plugin rewrites the signal there, at the
listener's entry, which DevTools hooks too (FCSE stacks the two).

`build-notebook.ps1` builds the gadget into the layer with the scripts in `notebook/`, each of which
says what it makes:

| File | What it is |
|---|---|
| `layer/mods/config/defaultusercontrols.xml/CATEGORY_MISC.xml` | the Notebook control, on Tab |
| `layer/mods/config/inputactionmapsingle.xml/weapons.xml` | Tab bound to `toggle_notebook` where the map key is bound |
| `layer/mods/config/inputactionmapcommon.xml/common_briefinginteraction.xml` | the same in the map the armory and other rooms without guns use, with the wheel, the left mouse button and X on signals of their own, `notebook_wheel`, `notebook_use` and `notebook_drop`, which the plugin turns into the on-foot ones while the notebook is out and into nothing otherwise |
| `layer/mods/languages/<language>/oasisstrings.fragment.xml` | the control's name in each language |
| `layer/mods/graphics/objects/equipment/notebook/` | the pages (`page.py`): two pages meeting at the spine, each a chain of four hinged strips, drawn with a copy of the map's `MAPTOP` material cut out by its alpha |
| `layer/mods/graphics/characters/_common/animations/equipment/equipped_gadget/*_eqnote*.mab` | the arms (`arms.py`): the map's banks on foot with the left hand moved off the pages and the right one holding the other edge in the idle's grip, mirrored |
| `layer/mods/graphics/move/movemgr.bin/`, `layer/mods/worlds/<world>/generated/<world>_depload.dat/` | MOVE weapon 9's (the map's) rules copied onto 44 and pointed at those banks, each registered where the map's is (`clips.py`) |
| `layer/mods/worlds/<world>/generated/entitylibrary.fcb/gadgets/Equipped/Notebook.xml` | the archetype in each world (`archetype.py`) |

The notebook works on foot only for now: the driving controls are left as they are.

### The Items page

The pages are the mockup's spread built in Magma and added to the HUD (`hud.mgb`), and drawn onto
the notebook's pages in the world rather than over the screen. `build-ui.ps1` makes it from each
retail `hud.mgb`, in both aspects and every language, and writes the parts it changes as fragments
under `layer/mods/ui/localized`, which merge with other mods' HUD fragments, and its two marker
textures under `layer/mods/ui/textures/io`:

| Area | What it holds |
|---|---|
| `a_io_notebook` | the sheet the notebook's pages show, laid untilted over the HUD's whole canvas, last on the HUD page |
| `a_io_page` | the spread and the index tabs, in the spread's own pixels, with the areas below, between two marker images; hidden in the package and shown by the plugin while the notebook is open, so it never lies over the screen where the plugin is not running |
| `a_io_inventory`, `a_io_papers`, `a_io_journal`, `a_io_contacts` | one page each |
| `a_io_portraits` | the buddies' portraits, hidden, for rows to copy |
| `a_io_paper_pictures` | the papers' pictures, hidden, for the post-it and the reader to copy; other mods add theirs |
| `a_io_postit` | the post-it, held by `common.mgb`'s paperclip, tilted at the right page's top |
| `a_io_postit_body` | everything on the post-it below the subtitle, instanced twice: in its place, and raised into the subtitle's line for a post-it with none, such as a belt item's or a Jackal tape's |

It is drawn the way the pause menu's paper pages are: the `notebook` texture, black Farcry2 ink with
no shadow, `common.mgb`'s post-it, paperclip, red line and brush stroke, cropped with the image's `OFFSET`
and `TILING`. The sheet is the spread with room above it for the index tabs, which stand up from the
left page's top edge behind the paper, out of the fingers' way: the open page's pulled up and white,
the others grey. Everything is written in the one ink; the only colour is the red line under the
selected row, tinted as the pause pages tint it. A note's text and a photo's caption, on the paper
being read, are in Caveat, a handwriting font (`notebook/fonts/`, under the SIL Open Font License):
`build-ui.ps1` has `jackall-cli mft build` draw it into `layer/mods/ui/fonts/` and add it to every
`fonts.mgb` and UI dependency list as fragments, which it reads from the install (`-Game`,
`C:\Games\Far Cry 2` by default). It has no Cyrillic or Greek, so a paper written in those draws as
nothing.
The post-it's gun pictures are the shop's `gun_icon_*` textures, multiplied onto the paper, one image
per gun, all but one hidden; the mortar and the three DLC guns, which have none, have their HUD
silhouette in ink.

`src/engine/paper.cpp` puts it on the pages, on DirectX 9 only: the notebook does not work on DirectX 10.
Its first and last images, `mark_begin` and `mark_end`,
are clear textures of a size no other has, caught as the engine's texture binders bind them. While
the notebook is open, the draws between them go into a target of the screen's size, with alpha,
instead of the screen; it is cleared to
a clear paper tone, so the filtered edges of the spread and its tabs fade into paper, not black. That
target is
copied into a mip-mapped texture, which is bound wherever the area map is: the notebook's pages draw
with a material named `MAPTOP`, which `CGadgetMapStrategy::SetMapTexture` fills with the area map,
and cut themselves out by the sheet's alpha, so their outline is the notebook picture's. Magma draws
after the world, so the pages show the frame before's page. A frame that ends before the last marker
goes back to the screen, and a device reset releases both targets.

`src/page.cpp` reads the game and writes into the elements the package exports as `IO_*`, through
the string assignment `CMagmaFacade::SetLabel` makes and `Element::SetVisible`
(`src/engine/magma.cpp`), and only again when what it shows changes:

- **Weapons:** guns 1 and 2 by their short name, marked with multiplayer's VIP letters A and B,
  then the machete. Their picture and condition are on the post-it.
- **Items:** stowed guns, other items with their count, and the player's diamonds; ten rows at a
  time, with how many more lie above and below beside the pause menu's arrow.
- **The belt:** syrettes (the ammo type `syringe`), malaria pills (the player's counters
  component), grenades and molotovs (the uses of the gadget of each category). The pills' post-it
  tells the malaria in the words the pause menu's Journal had for its level (the counters' `+0x68`,
  0 to 5), without the heading line those open with.
- **The post-it:** the selected row. A gun has its picture, full name, type (Pistol), condition,
  `<loaded> / <spare>` ammo (the spare rounds being the player's whole pool of its ammo, so a stowed
  gun's too), its upgrades and the multiplayer loadout's five ratings as brush strokes. The machete
  has its HUD icon, "Melee" and a note; the diamonds their HUD icon and a description under the name;
  a belt item its picture, count and the upgrades for it right under that.

The mouse wheel moves the selection along every list in reading order, the weapons, Items, then the
belt, underlining the row in red pencil; the notebook takes the wheel's `cycleweapon` signal while
it is out, so the gun in hand stays. It first opens on gun A, and keeps its place while
the game runs.

The left mouse button (`startshooting`, taken too) uses the selected row: gun A or B is stowed in
Items, and on Syrettes the click becomes the heal key's `heal`
signal, so the game puts the notebook away and uses a syrette as it does for H. A row with more than
one action opens a context menu instead: a stowed gun's is a scrap of post-it right of its row
(`a_io_menu`, instanced hidden beside each of the ten Items lines; the instances share the one area,
so its pencil lines are exported once, through the first), with "To slot A" and "To slot B". The wheel moves between them, a click puts
the gun in that slot, the gun there going into Items, while the notebook stays out, and the right
mouse button
(`draw_monocular`, taken only while something is open) or Esc closes it.

A gun's upgrades are the game's three icons, faint until bought: its operation manual, its repair
manual and the bandolier for its ammo. The syrettes have the two first aid manuals, and the grenades
and molotovs their bandoliers. Bought is a name in the wallet's list, as the shop names its items
(`ak47 repair manual`, `assault webbing`).

Names, classes and ratings are the shop's and the loadout's, matched by any part of the archetype,
so a variant such as the shop's `weapons.Special.LPO50.Persistent` or Mike's `.Mikes_Rusty` is its
gun; the full name and type are the string table's `WeaponBazaar/WEAPONBAZAAR_<shop name>_CRATE_NAME`
and `_DESCRIPTION`. The DLC guns, which the shop does not sell, have their short name, no type and no
manuals or ratings. A gun the table does not know is named from its archetype. The page shows at the end of each frame
(`GameThread::EachFrame`) and only while the notebook is open, so a HUD loaded meanwhile starts
hidden.

### The other pages

R, the map's `flipside`, turns the page while the notebook is out: Items, Docs, Missions, Buddies,
then Items again. In the UI's areas and exports and in the source they keep the names inventory,
papers, journal and contacts. The notebook takes the signal, as it does the wheel's, so it is not
turned over as the map would be. The turn is the pause menu's own: an instance of `common.mgb`'s
page flip area (`a_io_flip`, last on the spread, shown only while a page turns) at twice its speed,
its time set each frame without its keyframes' actions, since the area is the pause menu's too. Its
`SoundEvent`'s sound is played from the plugin instead, with the same id and type, and faded out to
end at half its length (see
[driving an area's timeline](../../docs/docs/magma-ui/engine-interop.md#driving-an-areas-timeline-from-code)).

Each page keeps its own selection. Each is an area of its own in the spread
(`a_io_inventory`, `a_io_papers`, `a_io_journal`, `a_io_contacts`), one shown at a time, with its
index tab pulled out over the spread; the post-it is shared, and hidden on a page with no rows. Every
text the game has is the game's, in the player's language, through its string table
(`src/engine/story.cpp`):

- **Docs** (`src/papers_page.cpp`): on the left the notes, photos and cassettes in Items, which
  leave the Items page's Items, and come from other mods: see
  [other mods' papers](#other-mods-papers); on the right the Jackal tapes found and then the
  Predecessor's, from the mission manager's two lists, each with its title and the game's line about
  it. The post-it shows a paper's opening; LMB (`startshooting`) lays a note or photo whole over the
  right page, on the post-it's paper turned upright (`a_io_reader`), the wheel turns a long note's
  sheets, and LMB, Esc (`show_pausemenu`), R or Tab put it back. LMB on a tape plays it through the
  game's own `CJackalTapeManager::PlayTape`, as the pause menu does, while the game runs on, and on the
  playing tape stops it (see [playing a tape](../../docs/docs/engine-internals/campaign.md)). LMB does
  the same on a cassette, which plays in the music manager's tape slot with the Jackal tapes' sound
  type and clicks, so its own sound
  needs none: the click their recordings start with, the stock sample `0x004ebec4` played through
  this mod's event `0x00FE0000` (`notebook/tape_click.xml`, encoded with `jackall-cli spk encode`
  into `layer/mods/soundbinary/`), then the cassette once the click has played; on a stop, the slot
  is stopped under it with the click their stop sounds play, `0x004EBECF`. Its bank and the clicks'
  are held loaded while the page lists it.
- **Missions** (`src/journal_page.cpp`): on the left the reputation level and its words, as the pause
  menu's Journal has them; on the right the current job, its objectives and the Underground's, as the
  pause menu's main page showed them (`src/engine/jobs.cpp`): every objective marker that is on, its
  texts from `Objectives` with the buddies' and lieutenants' names filled in by the game's own
  `GetDescriptionWithBuddyName`. The markers are read at most once a second.

The pause menu (`src/pause_menu.cpp`) no longer has the pages the notebook took, nor Resume, which
Esc does: while `CFCXPauseMenuPage::Setup` runs, `CListMenuPage::AddButton` leaves out Resume,
Journal, Buddies, Jackal Tapes and Predecessor Tapes, known by their words in the player's language.
Upgrades stays, as it lists every gun's manuals, what the shop still sells, vehicle and equipment
upgrades and the challenges, which the notebook does not. Its main page looks like the game-over
dialog, in the layer (`sp_pause_menus.mgb`): the dialog's dimming and post-it, the post-it at its
full size from the first frame rather than popping in, over the menu's clouds, with the menu's list
where the dialog has its own. The notebook spread, its post-it and paperclip, the glows, the
buddies' portraits, the job panel and the page flip it opened with are hidden. The game's code shows
the job panel whatever the layer says, so the plugin also skips the three methods that fill it.
- **Buddies** (`src/contacts_page.cpp`): the buddies met, from the buddies manager, all on the left
  page: the active buddies, the primary and the secondary (the manager's `+0x50` and `+0x54` point at
  their records), then the others, those at hand before the missing and the missing before the dead.
  Each row has a portrait, name and status, a dead buddy's in faded italic ink and a missing one's
  faded, its portrait too, and the post-it has their nationality, age and the first line the pause
  menu's Buddies page has. A row's portrait is copied from a hidden image of the same package
  (`a_io_portraits`); a faded row is a second set of texts and picture, shown in the normal one's
  place, since an element's colour cannot be changed at runtime.

Fill in the test window also gives Tales of Africa's note and photo and, through the game's own Lua
in DevTools' console, meets Frank, Flora, Marty, Josip and Warren, makes Frank the primary buddy and
Hakim the secondary (the game takes only a living one), kills Warren, and finds five Jackal tapes and
the Moroccan's.

### Other mods' papers

The notebook has no notes, photos or cassettes of its own: another mod places them in the world, and
a Docs page with none shows only the game's tapes. Everything about one follows from its Items id
by convention; the only data of its own is on its pickup.

For now the page also lists three placeholders for everyone, dummy content for later support of new
mission types, never in Items and never saved. They go when
Tales of Africa ships: [its README](../tales-of-africa/README.md) says how. Their sources are in
`notebook/`. `build-ui.ps1` makes the photo's texture from `photo.png`, and the cassette's bank,
`00fe0001.spk`, is the mp3 made Ogg Vorbis (`ffmpeg -c:a libvorbis -q:a 2`).

| What | Where |
|---|---|
| The pickup | a `CPickupMissionItem` whose archetype has the entity data `InventoryOverhaul.Item`, the Items id, and for a cassette `InventoryOverhaul.Sound`, its sound event written as the game writes one (`0x004E1C52`). After the engine's `CPickupMissionItem::Pick`, `src/pickups.cpp` puts it in Items |
| What it is | the id's first part: `Note.<name>`, `Photo.<name>` or `Tape.<name>` |
| Its words | the string table's section `Papers`: `<id>` its name on its row and post-it (else the id's last part), `<id>_FOUND` where it was found, `<id>_1`, `_2`... its sheets, read until one is missing; a title goes at the start of the first. A photo's caption and a cassette's description are its first sheet |
| Its picture | an image in `hud.mgb`'s `a_io_paper_pictures`, exported as `IO_PAPER_<ID>`, the id upper-cased with its dots made underscores: shown in a square, 94 wide on the post-it and 380 in the reader, so its texture is square or its material's `REGION` crops it square; what is clear in it shows the page. `SquarePicture` in `build-ui.ps1` fits any image whole into such a texture, clear around it, as the example photo's is. A paper with none shows its words only, and a note's post-it the stock envelope, `textures\hud\icons_objectives\icon_partner_mission`. It ships as fragments of every `hud.mgb`: the area, and `_materials.xml` and `_exports.xml` whole, the retail entries included, as `jackall-cli mgb fragments` writes them, since a list missing an entry removes it |
| A cassette's sound | `soundbinary\<id>.spk`, a bank of its own named after the event: `jackall-cli spk new <id> <ogg> --like 004e1c52.spk --unpositioned`, then `spk encode`. `004e1c52.spk` is a retail bank |
| Any other item | an id with none of those first parts is an item in Items, named by the id's last part; its description, shown on its post-it, is the string table's `InventoryItems/<id>_DESC`. Its picture is the malaria mosquito (`textures\common\mosquito`, its white multiplied away), as is a gun's the shop's tables do not know |

[Tales of Africa](../tales-of-africa/README.md) is such a mod: its note, photo and cassette are the
ones this convention was first seen working with.

## Testing

`build.ps1 -Install "<game>\bin"` builds the plugin, stages it into `layer\plugins\` and copies it into `bin\plugins\`. The layer goes
in with JackAll, alongside every other layer the install carries:

```
tools\JackAll\src\JackAll.Cli\bin\Release\net10.0\jackall-cli.exe mod build --game "C:\Games\Far Cry 2" --layer <each layer> --layer mods\inventory-overhaul\layer
```
