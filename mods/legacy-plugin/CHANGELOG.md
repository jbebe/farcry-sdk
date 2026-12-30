# Changelog

Notable changes to Legacy Plugin, loosely following [Keep a Changelog](https://keepachangelog.com/en/1.0.0/).

## [1.0.3] - 2026-12-30

### Changed
- **Aim toggle works on the map's monocular.** A tap of aim keeps it up until the next tap.
- **A quiet log.** Legacy Plugin writes to `fcse.log` only what failed.

### Fixed
- **Sprint toggle no longer loses a tap.** After a run that ended on its own, as when you stopped,
  aimed, reloaded or slid, the next tap of sprint only ran while the key was down.

## [1.0.2] - 2026-12-04

### Changed
- **The mod page rewritten.** The mod itself is the same as 1.0.1.

## [1.0.1] - 2026-11-18

### Changed
- **Needs FCSE 1.5.0.** Built for its plugin API 10; an older FCSE leaves this mod unloaded and says
  so in `fcse.log`.

## [1.0.0] - 2026-10-15

First release. Legacy Plugin brings other mods' `Dunia.dll` tweaks to the running game as settings,
so no patched `Dunia.dll` is needed. It is an FCSE plugin and needs FCSE 1.4.0 or later.

### Added
- **Seventeen tweaks other mods make by patching `Dunia.dll`**, each a row in the Mod
  Configuration menu that leaves the game as it shipped until switched on: briefings that keep
  control, keeping your weapon on a buddy rescue, no forced buddy rescues, no reputation drop, no
  diamond message, no blinking pickups, no save icons on the map, limited saving, the brown filter,
  no hit indicator, the HUD's fade-out time, skipping tutorial pop-ups, aim and sprint toggles,
  sprint turn, no rim lighting and no sprint and aim blur. From Scubrah's Patch, Realism Plus and
  FC2JackalFix.
