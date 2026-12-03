# Changelog

Notable changes to Vehicle Overhaul, loosely following
[Keep a Changelog](https://keepachangelog.com/en/1.0.0/).

## [1.3.0] - 2026-12-01

### Changed
- **Every car has the suspension physics**, the AI drivers' and parked ones too, each tuned as the
  real vehicle it depicts, solid axles and gearbox included. Engine sounds stay as they were: the
  overhaul's only on the car you drive. An AI car chasing you drives with its real vehicle's power
  alone: the game's catch-up boost, up to six times the power and twice the top speed, is gone, so a
  faster car outruns it.

### Fixed
- **A car you ride in as a passenger plays the game's own engine and tyres**, as in the opening taxi
  ride; the new sounds play only once you take the wheel.

## [1.2.0] - 2026-11-18

### Changed
- **Needs FCSE 1.5.0.** Built for its plugin API 10; an older FCSE leaves this mod unloaded and says
  so in `fcse.log`.
- **The new engine sounds play only on the car you drive.** Every other car sounds as in the game
  again: its own engine and revs, and its tyres at the game's level. Your car's tyres play 7 dB under
  the game's, where every car's were 10 dB down. A car you get out of plays the overhaul's engine-off
  before it goes back to the game's sounds.
- **The Land Rover tops out at 90 km/h**, where it ran out of revs at 52, so each gear pulls it
  further. A `bin\vehicle-overhaul.ini` from an earlier version keeps its own value: set Top speed
  to 2 in its `[Land Rover Series III]` section, or delete the file to start from the new tuning.

### Fixed
- **AI drivers' cars no longer scream at the top of their revs** in the new engine sounds: they play
  the game's own.
- **Headlamps show their lens and glare under dgVoodoo and DLSS injectors** too.

## [1.1.0] - 2026-11-07

### Removed
- **The third-person view**, with its Third-person view control and the quad's centred steering in
  it. It moves to [Third Person](https://www.nexusmods.com/farcry2/mods/396), which shows the player
  from outside on foot as well as at the wheel.

### Changed
- **Works alongside Third Person.** Both mods hook the call that gives a car its driver, and the
  car physics now set themselves up whichever of the two loads first.

## [1.0.1] - 2026-10-20

### Fixed
- **A car could drive on the wrong tuning.** Getting into a car, a buggy for one, could leave the mod
  not knowing which car it was, so it drove on the `[Other cars]` values instead of its own section
  of `bin\vehicle-overhaul.ini`, with the wrong weight and engine too. Your tuning was never lost; it
  is now used every time.

## [1.0.0] - 2026-10-19

### Added
- **A third-person view.** A new Third-person view control (V by default, rebindable under the
  vehicle controls) puts a chase camera behind the car you drive. It swings after the car's heading
  and height with a lag, so you see the body work on its suspension, and the mouse orbits it. You
  see your whole body at the wheel, with the game's own driving animations. Getting out, or moving
  to a turret or a passenger seat, puts the first-person view back; the view you chose is kept for
  the next drive.
- **Off-road physics on the car you drive.** No speed limiter, longer gearing, weak brakes that lock
  the wheels into a skid, the ground's own grip, softer springs and dampers, and a wider steering
  lock. AI drivers keep the game's physics.
- **Each car tuned as the real vehicle it depicts**: the Datsun 1200, the Land Rover Series III, the
  ZIL-130, the Unimog 406, the Jeep Wrangler, the Jeep Liberty, the buggy and the quad. Each carries
  its weight as high and as far forward as the real one, and the big trucks turn and lean slowly.
  The Land Rover, the ZIL-130 and the Unimog ride on solid axles that twist to keep both wheels down.
- **A real engine.** The revs come from the gearbox: the engine idles, slips its clutch pulling away,
  climbs to its own redline in each gear, and a rev limiter cuts in there. Gears change as in Far
  Cry 3, never while the clutch is out, and a car climbing a hill holds its gear. The ZIL-130 has its
  real five-speed gearbox, and the Jeep Liberty is an automatic.
- **New engine sounds for every car**, from recordings of real engines: an idle, a start and the
  revs, faded and pitched to the engine. A gear-change clunk on the Datsun, the ZIL-130 and the
  Unimog, and a recorded engine-off on the ZIL-130, the Unimog and the quad.
- **Quieter tyres**, 10 dB down, so they no longer drown out the engine.
- **Headlamps you can see.** Every lit headlamp shows as a bright point from afar and glares a little
  up close, on any car. The game lit the lenses of AI cars only.
- **New, muted paints** for the Datsun, the Land Rover, the big truck and the buggy.
- **The Datsun's chrome**: its bumpers, door handles, rims, grille frame and badge.
- **The big truck's grille** with thirteen new openings, and its **radiator fan** spinning while the
  engine runs.
- **A tuning file**, `bin\vehicle-overhaul.ini`, with every value for each car, and with DevTools
  a Vehicle Overhaul window of sliders for them.
