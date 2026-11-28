# Changelog

Notable changes to Map Overhaul, loosely following
[Keep a Changelog](https://keepachangelog.com/en/1.0.0/).

## [Unreleased]

### Changed
- **Needs FCSE 1.5.0.** Built for its plugin API 10; an older FCSE leaves this mod unloaded and says
  so in `fcse.log`.
- The held sheet creases sharply at its folds between flat panels, and its print is drawn at 2048 px,
  closer to the game's own detail. It is worn along its folds, rubbed and wrinkled, the most where they
  cross, and its top-right corner curls back under its own weight.
- Folded, the map shows loose folds looping round at its top and bottom, and its sheets stick out here and
  there behind the one you read, as a badly folded map's do.
- A compass in place of the GPS, in your saves too, its card coming slowly round to north as you turn, swinging a
  little past it and settling, its glass dimmed so the dial reads through it, and none of the GPS's objective icons
  or arrows on it. On foot the folded map is in your left hand on the game's own map hold, held at its edge and
  low enough to read, and the compass in your right; running with the full sheet, the compass comes into the right
  hand too. In a vehicle R swaps the map in your right hand for the compass, the hand dipping to your thigh and
  back, and R again brings the map back, folded to where you are.
- The held paper takes the world's light, toned so it does not glare or swing the eye's adjustment to light as it
  comes and goes.
- The map comes out folded down to the fold panel you are in, held at its edges in both hands. R puts it
  away and takes out the whole sheet, and again the folded one, to where you are then. Left mouse held
  reads either close.
- Sprinting with the map out, the sheet is carried folded, clear of the right hand's swing.
- In a vehicle the map is folded and held up over your right knee in your right hand; look down to read it
  whole. It swings up from beside your thigh turning with your hand, in 0.4 s, and the hand holding it
  drifts and gives with the car's jolts. Put away, the right hand goes back to the wheel.
- Taking the folded map out, with the map key or R, the left hand comes up into its grip rather than
  rising past it and dropping onto it; putting the full sheet away, the hands go down.
- The monocular raised over the map sits at the eye; the hold that keeps the sheet level no longer turns
  it off the view as you look up or down.

### Fixed
- **The monocular tags again.** With the monocular up, clicking on ammo, a mounted gun or another
  point of interest did nothing, as the click went to reading the map close.
- **Installs alongside Inventory Overhaul.** The folded map's animations ship as their own copy of the
  map's, where they replaced 18 of the game's animation states whole, so the two mods would not build
  together. Needs a JackAll newer than 1.9.0, or a Vortex extension newer than 0.8.0.
