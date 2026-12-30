# Changelog

Notable changes to the VSS Vintorez, loosely following
[Keep a Changelog](https://keepachangelog.com/en/1.0.0/).

## [1.1.3] - 2026-12-30

### Changed
- **The PSO shows its zoomed view in its own glass with Aiming Overhaul.** The scope data gives
  Aiming Overhaul the VSS's own ocular, measured on its mesh, in place of the old eyepiece values.
  Needs the Aiming Overhaul that brings scopes in the glass.

## [1.1.2] - 2026-12-01

### Fixed
- **A magazine sets off a red barrel, three shots an outpost's molotov or grenade supply.** The VSS
  fired the Dart Rifle's impact, the weakest of any gun: a barrel took 14 hits, more than a
  magazine holds. It now hits as hard as the MAC-10, a barrel going off on the 10th hit against the
  AK-47's 6th, as befits a subsonic round. A soldier still goes down from any hit.

### Changed
- **Needs JackAll 1.10.0 or the Vortex extension 0.8.1, or later.** The reload's animation
  fragments are written in their new form.

## [1.1.1] - 2026-11-18

### Fixed
- **The shot plays as it was made.** Its two sound banks shipped in a layout the game misreads,
  so each shot started with a click and came out muffled.

## [1.1.0] - 2026-10-09

### Added
- **Aiming Overhaul draws its scope as the Dragunov's PSO-1** rather than the Dart Rifle's hunting
  scope: the reticle, rim and eye position the VSS's scope measures to, which are the Dragunov's.
  Needs Aiming Overhaul 1.1.0 or later, loaded before the VSS.

### Changed
- **The steel reads as metal.** The body now reflects a faint cube map, on the steel only, and the
  steel's own colour is much darker so the reflection does not wash it out.

## [1.0.0] - 2026-09-04

### Added
- **The VSS Vintorez replaces the single-player Dart Rifle** — the VSS mesh on the Dragunov's
  skeleton and animation set, in all five LOD tiers, with its collision shape, its muzzle socket and
  its bounding boxes refitted to the new geometry.
- **Textures**, including a worn control map that grimes the weapon as its condition drops, and the
  HUD, bazaar and weapon-select icons. They ship on the tier retail uses for a weapon, a 512² base
  beside a 1024² `_mip0`, so the four state files weigh what the Dart Rifle's own do.
- **The name**, in all eleven shipped languages: ten strings across the bazaar, the challenge list
  and the statistics, plus the stealth-equipment advert that lists the weapon in prose.
- **A ten-round magazine off the sniper ammo pool**, semi-automatic rather than the Dart Rifle's
  prepare-shot, and the Dragunov's jam and break behaviour in place of a weapon that never failed.
- **The shot sound**, first person and third, replaced as sound banks rather than event ids.
- **A reload animation**, registered under the `dragunov` animation package so the clip actually
  plays, with the 17 MOVE graph fragments that point the weapon's states at it.

