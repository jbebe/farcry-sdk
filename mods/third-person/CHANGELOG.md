# Changelog

Notable changes to Third Person, loosely following
[Keep a Changelog](https://keepachangelog.com/en/1.0.0/).

## [1.0.4] - 2026-12-30

### Fixed
- **No legs over the steering wheel.** Going back to first person at the wheel or on a mounted gun
  drew your legs in front of the car until you got out.

### Changed
- **V keeps working alongside other mods.** Third Person finds the game's key handling the way our
  other mods do, so another mod's hook there cannot stop it.

## [1.0.3] - 2026-11-30

### Fixed
- **No legs in the way of a heal.** The legs under the first-person view go while you heal, with a
  syringe or a critical heal, and come back after it.
- **On foot and at the wheel each keep their own view.** The Third-person view key switched both at
  once. It now switches only the one you are in, and each is remembered for the session.
- **A game saved in third person loads with the player able to move.** The save kept the player out
  of first person, and the game only hands the player their controls back when they are in it.
  After a restart it loads in first person; press the Third-person view key to go back over the
  shoulder. Saves made with an earlier version load this way too.

## [1.0.2] - 2026-11-23

### Fixed
- **Works with the next Sky Overhaul.** It stores the game's depth image in half floats, which this
  mod's depth lookup turned away, leaving it without the scene's depth.

## [1.0.1] - 2026-11-17

### Changed
- **Needs FCSE 1.5.0.** Built for its plugin API 10; an older FCSE leaves this mod unloaded and says
  so in `fcse.log`.

### Fixed
- **Picking something up in third person no longer leaves you stuck mid-reach.** A gun, ammo, the
  medicine box, a diamond briefcase, a door or the bazaar computer is seen in first person while you
  use it, and the view goes back over your shoulder once you are done.
- **The crosshair over the shoulder no longer goes missing** after the machete or another weapon
  without one: drawing a gun in third person brings it back, as it does in first person.
- **The chase camera no longer snaps into the car** at every small leaf: behind the car it is only
  kept above the ground.
- **The shadow under your feet shows under dgVoodoo and DLSS injectors,** and stays when the game's
  window is resized.

## [1.0.0] - 2026-11-07

### Added
- **A Third-person view control**, on V by default and rebindable under Misc in Options > Controls,
  for first or third person on foot and at the wheel.
- **Third person on foot**, over the right shoulder, with the game's own crosshair and your shots
  landing on it. Aiming brings the camera closer and tightens the crosshair. You carry your gun low
  until you aim or fire, and the map, phone and notebook stay off your belt.
- **A chase camera at the wheel**, behind the car, swinging after it with a lag and orbited by the
  mouse, with you seen driving. It was Vehicle Overhaul's, which no longer has one.
- **A camera that keeps out of walls**: it pulls in quickly where the ground, a wall or a rock comes
  between you, and eases back out.
- **Your legs in first person**, striding as you walk and crouching with you, and a soft shadow
  under your feet.
