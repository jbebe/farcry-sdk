# Changelog

Notable changes to UFCP, loosely following [Keep a Changelog](https://keepachangelog.com/en/1.0.0/).

## [Unreleased]

### Fixed
- **Map icons after a load**: loading a save while the map was out, in the hand or on a car's
  dashboard, could crash the game a few loads later. The fix that keeps the icons still on the paper
  went on placing the map the load had freed.

## [1.5.1] - 2026-11-30

### Fixed
- **Machete swing**: the hand holds the machete through a swing as it does at rest. For the swing
  the game moved the machete behind the arms' drawing, so the fingers covered the handle until the
  swing ended. The blade is drawn in front of what it hits rather than sinking into it.
- **Critical healing on Infamous**: on the last bar the player bleeds out as on the other
  difficulties, so the critical healing animations play again. The game named a curve for Infamous
  that does not exist.

## [1.5.0] - 2026-11-21

### Fixed
- **Weapon switch after a shot**: after a shot from the M1903, the Ithaca, the Dart Rifle or the
  silenced shotgun, another weapon can be drawn at once, as it can mid-reload. The game waited
  until the bolt or pump had been worked. A gun switched away mid-cycle works it when drawn again.

### Changed
- **UFCP is a JackAll layer again**, for the weapon switch's change to the game's data, which
  merges with other mods' changes to the same state machine. It needs JackAll 1.9.0 or the Far Cry
  2 Vortex extension 0.8.0 or later; copying the DLL by hand no longer installs all of it.

## [1.4.0] - 2026-11-17

### Fixed
- **Menu cursor** follows a slow mouse movement. Each frame dropped whatever the mouse moved below a
  pixel, so moving slowly did nothing at all, the more so the higher the frame rate.
- **Map icons** sit still on the paper. They were placed less precisely than the map they lie on,
  so they shifted by less than a pixel as you walked or the hands swayed.
- **Monocular** turns with the mouse the way a scope does at its zoom. The zoomed view turned as fast
  as the unzoomed one, so the smallest movement jumped across the picture.
- **Grass under spot lights** is lit under dgVoodoo and DLSS injectors too. The fix needed a Direct3D
  device of its own to find the game's shaders, which dgVoodoo does not allow, so there the grass
  stayed dark.

### Changed
- **Needs FCSE 1.5.0.** Built for its plugin API 10; an older FCSE leaves this mod unloaded and says
  so in `fcse.log`.

## [1.3.1] - 2026-10-30

### Fixed
- **Grass under spot lights** is lit whichever way you face, under a light that casts shadows such as
  a flashlight. Most of that grass goes through a second version of the game's shader, which the fix
  did not cover, so it stayed black and only some of it lit.
- **Grass under spot lights** now works at other graphics settings. It only recognised the game's
  shaders as they are built at one anti-aliasing and vegetation setting, and did nothing at others.

## [1.3.0] - 2026-10-30

### Fixed
- **Random crashes on PCs with four or more cores.** UFCP gave the engine up to six job workers,
  and its jobs crash when two run at once. It keeps the engine's own single worker again.
- **Intel CPUs with performance and efficiency cores.** The game now runs on the performance cores
  alone, chosen by itself, so nothing the frame waits for lands on a slower core. Where they have
  fewer than 8 threads, and on any other CPU, it keeps every processor.

### Removed
- **Processor affinity.** The game's processors are chosen for it now, so the setting is gone, and
  an affinity the game was started with is replaced as well.

## [1.2.0] - 2026-10-29

### Added
- **Weapon field of view**, for the weapon and arms: the same as Field of view by default, or 45 to
  140 degrees of their own.

### Changed
- **Field of view** now widens the weapon and arms along with the view, unless Weapon field of view
  gives them an angle of their own. They used to stay at the game's own 75 degrees whatever the
  setting.
- **Field of view** leaves the game's own widescreen field of view setting in charge
  (`WidescreenFOV` in `GamerProfile.xml`, on by default). With it off, the view used to be widened
  as if it were on.

## [1.1.1] - 2026-10-15

### Fixed
- **Startup crash on many-core PCs.** On a PC with 32 or more logical processors, such as a 16-core
  CPU with hyperthreading, the game closed a few seconds into the splash screen. The game's own
  hardware detection counted the processors in a loop that never ended on such a machine; it now
  stops after the 32nd.

## [1.1.0] - 2026-10-15

### Changed
- **Field of view** now applies in cutscene-style first-person animations (healing, repairs, doors,
  getting in and out of vehicles) and on ladders, which used to pull it back to a narrower framing.
  The hang glider is no longer narrowed either and flies at its own angle, as the game shipped.
  At an arms dealer's computer the view is the game's own again, zoom onto the screen included, and
  eases back to the setting as the player gets up.

## [1.0.0] - 2026-10-12

First release. UFCP fixes bugs Ubisoft never patched, in the running game rather than in the files
on disk. It is an FCSE plugin and needs FCSE 1.4.0 or later.

### Fixed
- **Jackal tapes** advance through the set again. In the southern map the same recording, usually
  #09. Stealing Boots, played on every pickup.
- **Predecessor tapes**: the seven Intel Bonus predecessor missions are back. They ship in the game
  but sat behind an ownership check that can no longer succeed.
- **Machetes**: the Primitive and Homemade machetes are back, behind the same kind of check. Pick one
  in Options → Game → Machete Type.
- **Exit crash**: quitting through Exit Game closes the game instead of crashing it.
- **Mouse speed cap**: a fast flick no longer turns the view less far than a slow one.
- **Loading screens** run at the 30 FPS they are paced for, not far below it.
- **Grass under spot lights**: headlights and flashlights light the grass they shine on.
- **CPU and GPU use**: the engine uses every processor it has, stops spinning idle threads and
  burning a whole core on its own frame cap, and lets the GPU work a frame ahead.

### Added
- **Field of view**, 65 to 140 degrees, for the view on foot. The weapon and arms, the sights,
  scopes and vehicles keep their own, and cutscenes, ladders and the hang glider keep their framing.
- **Maximum frame rate**, through the engine's own limiter: 60 Hz by default, unlocked, the screen's
  refresh rate or 30 to 240 Hz. A change applies without a restart.
- **Display mode**: borderless, from the next launch.
- **Processor affinity**: all cores, physical cores only, 4 cores or 1 core. Fewer processors is the
  old workaround for NPCs bouncing on machines with many cores, at a cost in performance.

Much of the input, field-of-view, frame-rate and utilisation work is ported from FC2JackalFix
(https://github.com/TGP482/FC2JackalFix), MIT, by Joshhhuaaa and TGP482.
