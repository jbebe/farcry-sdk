# Changelog

Notable changes to Map Overhaul, loosely following
[Keep a Changelog](https://keepachangelog.com/en/1.0.0/).

## [1.0.2] - 2026-12-30

### Fixed
- **Removing the mod no longer takes the map with it.** A save kept the folded sheet's arms, so without
  the mod only your hand came up. To mend such a save, load it with this version and save again.
- **The opening tutorial goes on when you open the map,** without pressing R first.

## [1.0.1] - 2026-12-17

### Fixed
- **The map shows where missions are given again.** A mast, an arms dealer, the Underground, Mike's bar,
  either faction's headquarters or Pala carries the game's own icon while a job is waiting there.

### Changed
- **World 1's exit is no longer marked.** There is one road to Bowa-Seko.
- **A quieter log.** Map Overhaul writes to `fcse.log` only when something does not work.
- **Reading the sheet close keeps working alongside other mods.** Map Overhaul finds the game's key
  handling the way our other mods do, so another mod's hook there cannot stop it.

## [1.0.0] - 2026-12-01

### Added
- **A real map.** Each world is a 1:3 600 military topographic sheet drawn from the game's own terrain:
  height tints, contours, rivers and lakes, roads and tracks, the railway, every building and the places
  by name. Leboa-Sako and Bowa-Seko are two sheets of one series, the grid running on from one to the
  next, and the map you hold shows the world you are in, from the moment act 2 takes you there.
- **The previous owner's notes** in blue ballpoint: the guard posts, safe houses, arms dealers and bus
  stops, and a word on each place from the game's own text.
- **No you-are-here arrow.** The map shows only your mission's targets, each at its place on the paper.
- **Folded or open.** The map comes out folded down to the part of the sheet you are in, in your left
  hand, with the compass in your right. R puts it away and takes out the whole sheet, held open in both
  hands; R again folds it to where you are now. Running, you carry it folded. Holding the left mouse
  button reads either close, and the sheet stays level as you look up and down past it.
- **Paper** creased at its folds, worn and wrinkled, one corner curling, folded a little badly, and lit
  by the sun and shade around you.
- **A compass in place of the GPS**, in your saves too, its needle swinging round to north as you turn.
  The GPS is gone from the vehicles' dashboards as well.
- **In a vehicle** the folded map is held behind the steering wheel, and R swaps it for the compass in the
  same hand. The boats and the quad keep their own animations.
- **A diamond receiver** on your belt in place of the GPS's diamond light: while the map, the compass or
  the monocular is out, it beeps for an unopened diamond case within 50 m, faster as you near it. The
  opening mission and the tutorial tell you to take out the map, in every language.
- **Plain road signs**: no arm coloured toward the job you are on.
- **Needs FCSE 1.5.0**, and JackAll 1.10.0 or the Vortex extension 0.8.1 to install it.
