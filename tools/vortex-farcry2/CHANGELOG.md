# Changelog

Notable changes to the Vortex Far Cry 2 extension, loosely following
[Keep a Changelog](https://keepachangelog.com/en/1.0.0/).

## [Unreleased]

### Added
- **Shader mods work.** A mod's shader files are built into `shadersobj.dat`, where the game reads
  them, instead of `patch.dat`, where it never does. Purging puts the original back.

## [0.8.1] - 2026-11-30

### Fixed
- **Mods that copy a weapon's or animal's animations onto a new value install together,** such as
  Inventory Overhaul and Map Overhaul, which Vortex refused to deploy side by side. Such mods need
  their releases made for this version.

## [0.8.0] - 2026-11-21

### Added
- **Mods that change the pawn's state machines merge.** A mod can ship only the groups and states of
  a `*.gosm.xml` it changes, such as UFCP's weapon switch, and the extension merges them with every
  other mod's, where two such mods used to replace each other's whole file.

### Fixed
- **Deploy works while JackAll is open on Windows 10 1809 and older, such as LTSC 2019.** It failed
  there with "Cannot create a file when that file already exists".

## [0.7.0] - 2026-11-15

### Added
- **A warning when two mods give different sounds the same id.** The game can crash once both mods'
  sound banks are loaded; the deploy still installs both and names the two mods and their banks.
- **Mods that change game settings or particle effects merge.** A mod can ship only the blocks of
  `gamemodesconfig.xml` and the particle effects it changes or adds, and the extension merges them
  with every other mod's, where two such mods used to replace each other's whole file. Difficulty
  Overhaul's hit locations and blood and Aiming Overhaul's muzzle light and flashes ship this way.

### Fixed
- **Vortex finds FCSE in `bin` on its own.** The tool's path lookup no longer fails when Vortex scans
  for it.

## [0.6.0] - 2026-10-28

### Added
- **Mods that change the AI's brains merge.** A mod can ship only the plans and tasks of a brain it
  changes, and the extension merges them into the game's own brain alongside any other mod changing
  the same one. Difficulty Overhaul ships its soldier changes this way.
- **Mods that add fonts, or add to what the HUD and menus load, merge.** A mod can ship only its own
  entries of a UI dependency list and its own fonts in `fonts.mgb`, and the extension merges them
  with every other mod's, where two such mods used to replace each other's whole list.

## [0.5.0] - 2026-10-16

### Changed
- **Old full-patch mods merge with mods that edit the same weapons, vehicles and characters.** An
  archetype such a mod copied into the patch override comes in as the values it changed, in the world
  libraries the game would otherwise read, where newer mods edit them. Before, the copy hid every
  other mod's edit to it: GORE's weapon copies, for one, turned off Aiming Overhaul's tracers and
  scopes. Reinstall an old mod for it to come in this way.
- **An old mod's deletions from the patch override are kept**, and files no engine code path loads,
  such as a world's `entitylibrary_full.fcb`, are left out.

## [0.4.1] - 2026-10-15

### Fixed
- **A clean GOG install no longer looks modded.** Vortex asked to accept the current `patch.dat` as
  the original on GOG installs that were untouched, because only Steam's original was recognised.
- **A mod that changes part of a file the campaign DLC also carries changes the DLC's copy**, the
  one the game reads, instead of the base game's.
- **Combined `.fcb` files carry the right header counts**, the ones the game sizes its object pool
  from, when two mods add to the same entry.
- **Mod files saved as UTF-8 with a byte order mark install** instead of failing the build.
- **An old full-patch mod built on Steam installs clean on GOG**: entries it left as Steam's patch
  has them are no longer taken for its changes.
- **A failed build says what went wrong** rather than a generic error.

## [0.4.0] - 2026-10-08

### Added
- **Installing a mod that contains an FCSE plugin now installs FCSE too**, downloaded from Nexus
  Mods and enabled, if it isn't already there. With a free Nexus account, which can't download
  directly, a prompt offers to open FCSE's Nexus page instead. While an enabled mod has a plugin
  and FCSE is still missing, this repeats every time Vortex starts, and the mod shows a warning icon
  in the mods list that gets FCSE when clicked.
- **Installing FCSE makes it what Vortex's Play button starts**, unless you already picked another
  default launcher. Disabling or removing it hands Play back to the game straight away.
- **Starting the game without FCSE while a mod has a plugin asks first**, offering to start it with
  FCSE instead, since the game on its own never loads plugins.
- **Starting the game while mods are still being applied waits for them.** Vortex reports a mod
  installed before its files are built into `patch.dat`; the game now starts once that is done.
- **Mods that add controls combine.** A mod can ship just the controls category and action map it
  adds to, and two mods adding to the same one both keep theirs.
- **Mods that change the HUD or menus combine.** A mod can ship just the parts of a `.mgb` it
  changes, and two mods adding to the HUD both keep theirs.
- **Mods that add to the same entry combine.** Two mods adding components or FCSE entity data to one
  archetype, event links to one entity, dependencies to one level package, or edits to different
  parts of one animation state both keep theirs. Only two mods giving the same field different
  values conflict, and the conflict says where inside the entry they disagreed.
- **The conflicts notification lists every change a mod lost**, not only two mods editing the same
  part of one entry. It now also lists two mods shipping different copies of one whole file, and an
  entry a fragment replaced inside another mod's whole-file copy, which load order cannot fix. Each
  line says which mod won and what to do about it.
- **A plugin file that couldn't be deployed has an "Open folder" button** on its warning.

### Changed
- **The notification while mods are applied says not to start the game yet**, so Vortex's earlier
  "installed" message is no longer mistaken for the end.
- **The modded-`patch.dat` warning tells GOG players how to restore the game files**, not only
  Steam players.

## [0.3.0] - 2026-10-02

### Added
- **A mod can override the animation graph one state at a time**, the dependency index one
  resource at a time, and the string table one string at a time, through `movemgr.bin`,
  `<world>_depload.dat` and `oasisstrings.fragment.xml` fragments. Two mods touching different parts
  of these files now merge instead of one overwriting the other.
- **A world's descriptor splits per mission and per section**, and its `omnis`, `managers` and
  `mapsdata` per entity. A `_layout.xml` moves entities between mission layers or deletes them one
  at a time.
- **Legacy mods import as the edits they actually made.** Every container is split, not only
  `.fcb`, and an editor's float rounding is ignored, so an old `patch.dat` mod no longer claims
  thousands of edits it never made and merges with the rest of the load order.

### Changed
- **Breaking: a whole-file `oasisstrings.rml` override is refused.** Ship an
  `oasisstrings.fragment.xml` holding only the strings you change. A legacy mod's string table is
  converted on import.

### Fixed
- **Mods built on these fragments installed without them.** 0.2.0 packed the fragment files into
  `patch.dat` as loose files the game never reads, with no warning. The VSS Vintorez left the player
  with empty hands, a frozen animation and no weapon switching, and kept the name "Dart".

## [0.2.0] - 2026-08-18

### Changed
- **A mod archive is now shaped by two reserved folders at its root, `mods\` and `plugins\`**,
  either alone or together, replacing 0.1.0's literal `Data_Win32\` prefix. `mods\` holds game files
  at any depth and is compiled into `patch.dat`; `plugins\` holds an FCSE plugin's `.dll`/`.lua`
  files and is mirrored into `bin\plugins\`. Archives built for 0.1.0 need their tree moved under
  `mods\`.
- **A `.fcb` container's entities are now standalone files**, one per entity, at a path mirroring
  its place in the library — `generated\entitylibrary.fcb\vehicle\Land\Jeep.xml` — rather than the
  one numbered XML per category that 0.1.0 used, which was the layout Gibbed's extractor produces.
  A mod's own files change shape with it.
- **An FCSE plugin is no longer a mod type of its own.** It rides in a layer's `plugins\` folder, so
  one archive can ship an asset mod together with the plugin that drives it, and disabling that mod
  removes both halves. The FCSE loader itself is still recognized separately and deployed to `bin\`.
- **Load order only decides genuine conflicts now.** Two mods overriding different entities of the
  same `.fcb` container no longer meet at all, and the conflict report names the archetype or placed
  entity that was actually contested rather than the file holding it.
- Installing and deploying were rebuilt against JackAll's reworked `mod` CLI, which is what the
  extension shells out to for everything that touches the game's archives.

## [0.1.0] - 2026-07-30

### Added
- **Installing mods from Nexus**, including the legacy `patch.dat`/`patch.fat` mods most of the
  existing Far Cry 2 catalogue is distributed as, which are converted at install time to keep only
  what differs from the base game.
- **Load order**, applied top to bottom with the bottom mod winning, and a purge that restores the
  game's pristine archives rather than unwinding what was applied.
- **FCSE support** — the loader and its plugins install and deploy through Vortex alongside asset
  mods.
