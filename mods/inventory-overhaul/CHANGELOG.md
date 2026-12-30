# Changelog

Notable changes to Inventory Overhaul, loosely following
[Keep a Changelog](https://keepachangelog.com/en/1.0.0/).

## [1.1.3] - 2026-12-30

### Changed
- **The notebook's keys keep working alongside other mods.** Inventory Overhaul finds the game's key
  handling the way our other mods do, so another mod's hook there cannot stop them. Where one did,
  the notebook would not open and its pages covered the screen.

### Fixed
- **The notebook's pages no longer cover the screen.** Where the mod's plugin was not running, as
  with the game started without FCSE or an FCSE too old for the mod, every page of the notebook lay
  over the whole screen for good. Nothing of the notebook is drawn there now.

## [1.1.2] - 2026-11-30

### Changed
- **A quiet log.** Inventory Overhaul writes to `fcse.log` only what failed, no longer each gun moved
  and each part found.

### Fixed
- **The notebook is hidden while put away.** The game hangs it on your body, where an animation such as
  taking a malaria pill can bring it into view.
- **No guns in hand where the game puts them away.** In a safe house, a headquarters or another place
  where guns are put away, a gun picked up or switched to came up in your hands and would not fire.
  It now stays away, as the game keeps it.
- **Installs alongside Map Overhaul.** The notebook's animations ship as their own copy of the map's,
  where they replaced 18 of the game's animation states whole, so the two mods would not build
  together. Needs JackAll 1.10.0 or the Vortex extension 0.8.1, or later.

## [1.1.1] - 2026-11-21

### Fixed
- **A gun can be picked up with a jammed gun in hand.** The game refused the pickup until the jam
  was cleared, which cost the swap in a fight; the jammed gun is now dropped for the new one.

## [1.1.0] - 2026-11-17

### Added
- **Malaria on the pills' post-it,** in the words the pause menu's Journal had for how sick you are.
- **The camo suit in Items** once you have bought it.
- **The notebook in the armory** and the other rooms where you carry no gun.

### Changed
- **Where a gun you pick up goes:** into gun A when both slots are empty, into the empty slot when
  one is, and with both full in place of the gun in hand, or gun A when neither is in hand. The
  same holds for a gun taken from the armory's wall.
- **Needs FCSE 1.5.0.** Built for its plugin API 10; an older FCSE leaves this mod unloaded and says
  so in `fcse.log`.
- **Gun A on key 3, gun B on key 2,** as the game has the primary and the secondary; a save from
  before the mod puts the primary in A.
- **The notebook first opens on gun A**, whichever gun is in hand.

### Fixed
- **The mouse wheel reaches both guns:** it goes through the machete, gun A and gun B, where it
  reached only one of two guns of the same class.
- **The HUD's swap icon shows the gun a pickup replaces:** the gun in hand, or gun A when neither is
  in hand, and nothing while a slot is free. It showed the carried gun of the pickup's class, or
  nothing when you carried none of that class.
- **The notebook's pages are drawn on its paper under dgVoodoo and DLSS injectors too,** where they
  lay flat over the screen.
- **Every gun has its picture and name on the post-it:** guns bought at the armory, such as the
  flamethrower, and Mike's rusty ones showed the mosquito and a word like "Persistent". The sawed-off
  shotgun, the silenced shotgun and the crossbow have theirs too.
- **A dropped gun falls onto its side** instead of landing upright on its edge.
- **A gun's condition follows its wear:** new, used, worn and failing, where every gun read "new"
  until it was about to break.
- **The cassette's sounds no longer share ids with Vehicle Overhaul's,** which could crash the game
  with both installed.
- **A gun dropped from Items lands once,** where it could land twice, or land and stay in a slot.

## [1.0.0] - 2026-11-01

### Added
- **Two guns of any class.** Gun A on key 2 and gun B on key 3, whatever their class. A gun you pick
  up with two carried takes the place of the one in hand, and key 4 draws nothing.
- **A notebook on Tab**, held in both hands while the game runs on, on foot. The wheel moves along
  its rows, R turns the page, the left mouse button uses a row and X drops it.
- **Items.** Stow a gun with a click and keep up to four guns in all, slots included; each keeps its
  wear and its loaded rounds. Click a stowed gun for a small menu that puts it in slot A or B.
- **Items page:** your guns, your items, your diamonds and the belt, with a post-it for the selected
  row showing its picture, condition, ammo, upgrades and ratings. Clicking the syrettes heals.
- **Docs, Missions and Buddies pages,** in place of the pause menu's Journal, Buddies, Jackal Tapes
  and Predecessor Tapes: tapes play and stop with a click while you keep moving, and the current job,
  your reputation and the buddies you have met are in the game's own words.
- **X drops the gun in hand** at any time, on a new Drop control.
- **Other mods can add notes, photos, cassettes and items** to the notebook by following a naming
  convention. For now the Docs page lists a note, a photo and a cassette as dummy content, for later
  support of new mission types; saves keep nothing of them.
