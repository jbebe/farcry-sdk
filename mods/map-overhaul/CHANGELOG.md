# Changelog

Notable changes to Map Overhaul, loosely following
[Keep a Changelog](https://keepachangelog.com/en/1.0.0/).

## [Unreleased]

### Added
- World 2 has its own sheet: Bowa-Seko, sheet 4 of the series, its grid going on from world 1's to the
  north, with the previous owner's notes on its places. It is the map you hold in world 2, from the
  moment act 2 takes you there, and it is on world 2's area maps, world map and town plans.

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
- A diamond receiver on your belt in place of the GPS's diamond light: while your map, compass or monocular is out,
  on foot or in a vehicle, within 50 m of a diamond case you have not opened it beeps 20 times a minute, quickening to 130 a minute as you reach the case, and keeps quiet while the
  game is paused. The case no longer beeps itself. The opening mission and the tutorial's hints tell you to take
  out the map and listen for the receiver, not the GPS's light, in every language.
- The map comes out folded down to the fold panel you are in, held at its edges in both hands. R puts it
  away and takes out the whole sheet, and again the folded one, to where you are then. Left mouse held
  reads either close.
- Sprinting with the map out, the sheet is carried folded, clear of the right hand's swing.
- In a vehicle the map is folded and held behind the steering wheel in your right hand, with the same room
  in every car; look down to read it whole. It swings up from beside your thigh turning with your hand, in 0.4 s, and the hand holding it
  drifts and gives with the car's jolts. Put away, the right hand goes back to the wheel.
- Taking the folded map out, with the map key or R, the left hand comes up into its grip rather than
  rising past it and dropping onto it; putting the full sheet away, the hands go down.
- The monocular raised over the map sits at the eye; the hold that keeps the sheet level no longer turns
  it off the view as you look up or down.
- Road signs stay plain white: no arm turns red, blue or yellow toward the job you are on.

### Fixed
- **The body no longer bends over the map.** Holding it, the whole upper body turned about the eye, half
  crouching as you looked down at the folded map and swinging what hangs from the chest out with it. Only the
  arms move now, holding the sheet where it was as far as they reach, the full sheet coming in toward you as
  you look far down at it; the rest of the body keeps the game's pose.
- **The map in a boat and on the quad.** It hung in the air above you on the swamp boat and could not be seen
  at the fishing boat's wheel or on the quad. They now play their own animations with the folded sheet between
  your thumb and index. In the swamp boat R puts it away and takes the compass out in its place, in the same
  hand; at the fishing boat's wheel and on the quad R takes your hand out of view and brings the compass up in
  it, as in a car.
- **No black rectangle at your side.** Put away, the map hangs at your side as the game's own does,
  and the sheet is big enough to reach into the view, as when taking a malaria pill or a mission's
  documents. It is hidden while put away.
- **The monocular tags again.** With the monocular up, clicking on ammo, a mounted gun or another
  point of interest did nothing, as the click went to reading the map close.
- **Installs alongside Inventory Overhaul.** The folded map's animations ship as their own copy of the
  map's, where they replaced 18 of the game's animation states whole, so the two mods would not build
  together. Needs a JackAll newer than 1.9.0, or a Vortex extension newer than 0.8.0.
- **Loading a save mid-game no longer crashes.** Loading from the pause menu while playing dropped to the
  desktop, as the mod still held the player and the map from the world being unloaded.
