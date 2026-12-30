# Changelog

Notable changes to Aiming Overhaul, loosely following
[Keep a Changelog](https://keepachangelog.com/en/1.0.0/).

## [1.6.2] - 2026-12-30

### Fixed
- **Your hands stay in view at doors and computers.** With Gun near walls on, opening a door or
  sitting down at an arms dealer's computer swung your hands out of sight, as the door or the desk
  counted as a wall in front of the gun.

## [1.6.1] - 2026-12-30

### Fixed
- **No crash on the way to the menu.** On some PCs the game went down after a long load, as the view
  around a scope was drawn before the screen's size was known.
- **Scopes on DirectX 10 are the game's own again**, as the requirements say, where they were black. The
  same holds on a graphics card that refuses what the scope in the glass needs.
- **Guns held alike no longer spoils the game's own scopes.** With Scope in the glass off, a scoped rifle
  was moved as if down its irons, so its zoom was off and its reticle gone.
- **The AR-16's scope on another gun works with Scope in the glass off.** The gun vanished as you aimed.
  The game has no picture for that scope, so it always shows in its glass.
- **The gold AK-47's holo sight has its dot, and its laser leaves the emitter.** Both were placed 0.15 m
  off the gun.

## [1.6.0] - 2026-12-20

### Added
- **Guns held alike.** Each gun sits where it suits it, at the hip, down its iron sights, down a
  holographic sight, and with your eye nearer or farther behind a scope's lens. The guns move, never
  your eye, so you stand as tall as the game made you. Its own setting, Guns held alike.
- **An inspect pose for Weapon Customization's selector.** While the accessory selector is open the gun
  comes up held across the view, muzzle left, its left side and top toward you, your arms bending at
  the elbows to hold it with the shoulders kept, the game's own idle animation held off, and fire and
  aim wait until it is lowered. A pistol, the Uzi or the MAC-10 turns in your right hand instead, the
  hand staying on its side and the pose held on every frame. Nothing changes without Weapon
  Customization.
- **A laser pointer for Weapon Customization's guns.** A small red spot of real light where the barrel
  points, green on the Soviet guns it marks, lighting the first thing in its way, grass blades too, but not the trees around it, with a
  glare washed out against bright surroundings and hidden behind the gun down the sights; it dims past 20 m, faint at 80 m even at night,
  and by day it is a third as strong as at night; and a very faint beam. It is off while you aim down
  the sights or a scope. While it is on, shots leave the muzzle along the barrel. Nothing changes
  without Weapon Customization's laser.
- **Follows the sights Weapon Customization fits.** The gun in hand's data is read again when
  Weapon Customization changes it. A scope fitted to a gun with no sight picture of its own shows
  its zoomed view in its glass as every scope does; a holographic sight is seen through, its small lit red dot staying on the middle of the view
  inside the sight's window as sway moves the gun and moving with the muzzle as a turn swings it, and a gun whose iron sight line rises from its
  bore (`AimingOverhaul.SightPitch`) is turned about the eye so the line lies along the view.
  Nothing changes without Weapon Customization.
- **Full auto pulls the gun back.** Each round of a burst pushes the gun and your arms back, all
  the way by the third round, and it holds there until you let go: 3 cm on an AK-47, more on light
  guns, less on the machine guns. From the hip and down the iron sights.
- **Full auto rocks the view.** Each round widens the field of view a little and springs back, more
  for a stronger round: the PKM and FAL most among the rifles. Not down a scope.
- **Single shots kick the gun back.** Each shot of a pistol, a shotgun, the M1903, the Dragunov or
  the AS50 knocks the gun back and widens the view, coming back slower the harder the round: an
  AS50 hardest, back in a second. Down their scopes the gun kicks as hard and as slowly.

### Changed
- **The ACOG's picture is tinted green and the MGL's orange.** The coating on the AR-16's scope and
  the MGL-140's sight colours what you see through it; every other scope is tinted as before.
- **The selector's messages are this mod's own**: it listens for `AimingOverhaul.Inspect` and
  `AimingOverhaul.GunChanged`, which Weapon Customization sends from this version on.
- **Scopes in the glass.** Down a scope the gun stays in view at your eye, and the magnified view
  shows only in the scope's lens, with its reticle exactly where the shot goes, the lens 35% of the
  screen's height on every scope; around it the view is unmagnified, softly out of focus and darkened
  to match the world as drawn (Surroundings blur, Surroundings brightness); the picture stays on the
  eyepiece from the first moment, turning and leaned too. Raising
  it, the gun comes to your eye in one motion, from just below its place and never past it, the view blurs over its own time (Scope blur), the
  full view fades into the soft one as the zoom comes in, and the picture opens from the side as
  your eye comes onto the scope; lowering it is the mirror. Your eye off to a side darkens the
  picture with a crescent and too far back narrows it to a ring, as a real scope does. A scope held
  to your eye lags a little behind your turns and moves, and its picture and shots follow it; the
  AR-16's short scope moves with the gun, and its shots go where it points, leaned too. This replaces the black eyepiece drawn over a zoomed
  view, on every magnifying scope; the holographic sight is unchanged. One setting, Scope in the
  glass, takes the place of Scope eyepiece and Scope surroundings.
- **Focus down the iron sights.** Aimed down iron sights, hold sprint: you hold your breath, the
  view narrows to twice the magnification over two seconds and the edges darken, for as long as
  your heartbeat lets you. A shot ends it, and so does running out of breath; sprint again to
  focus again. Its own setting, Focus; hold breath down a scope is unchanged.
- **Crouching and standing dip the gun.** A crouch or a stand dips the gun a little and lets it
  settle, at the hip, down the sights and down a scope. Stance sway in the window sets how much.
- **A slight zoom for aiming.** Down every gun's iron sights, a holographic sight and around a
  scope's lens the view narrows by the same small step from your own field of view, 1.1 times,
  instead of each gun's own zoom. Iron sight zoom off still keeps your own field of view down iron
  sights.
- **Scopes have solid glass.** A scope's lenses are dark coated glass with a faint reflection
  instead of see-through, so a scope at the hip no longer looks hollow.
- **A scope's lost iron-sight effect and spread are decided in the plugin.** The scoped guns lose
  them while their scope is drawn, as before, and the weapon data keeps the game's own values, so
  the same gun on its iron sights has them back. A scoped shot has no spread from the moment the
  scope is up, and soldiers' guns of the same kind are never touched.
- **The lean keys keep working alongside other mods.** Aiming Overhaul finds the game's key handling
  the way our other mods do, so another mod's hook there cannot stop them.
- **A smaller download.** The zip leaves out the copies of the data made for DevTools' test range,
  which a game without DevTools never reads.
- **Each gun shakes by its weight.** Full auto's shake and spread go by how hard the round pushes
  against the gun's weight, twice as hard for the Uzi and MAC-10 held in one hand. The AK-47 is as
  it was; the Uzi and MAC-10 shake and spray more, the PKM and M249 much less. Held in one hand,
  the Uzi and MAC-10 are only half steadied by standing still or aiming. An
  `aiming-overhaul.ini` from before keeps the old values; delete it for the new ones.
- **Shotguns don't throw the view up.** The game's own climb and drop after each shotgun shot is
  gone; the shot's short kick stays. The USAS-12 now shakes, pulls back and widens in full auto
  like the rifles.
- **Quicker sway on the move.** Walking, the sway runs three times as fast as standing still, where
  it ran twice as fast.
- **Turns leave the gun further behind.** At the hip the gun points up to 6° behind a quick turn,
  12° at most, and down the iron sights it turns 2.25° about its middle, 6° at most: half again as
  far as before.
- **The gun is carried higher after a sprint**, so it stays in sight at the bottom of the screen.

### Fixed
- **No hitch the first time a scope comes up.** The first raise of a scope in a session no longer
  stalls the game for a moment.
- **A gun brushed by something comes back up.** When something passed close in front for a moment,
  the gun near walls could swing down a little and stay down for good. It now comes back up once
  nothing is in its way.
- **A mounted gun is left with the key that mounts it.** After rebinding Interact, a mounted gun
  could still only be left, and a downed buddy healed, with F. Both now follow Interact.
- **Hits in a row keep the view dark.** A hit while the view was still dark from the last one
  cleared it for a moment before darkening it again. It now darkens from where the view is.
- **Soft grain on low health.** The grain on the last health bars showed as hard-edged squares. It
  is now soft specks of the same size.
- **Weapons with short names.** A weapon whose name has 15 characters or fewer was read as
  nameless, so it got none of its own scope or tuning. None of the game's own weapons has a name
  that short.
- **No sharp ring around the front sight.** With gun blur on, a few pixels around the front sight
  stayed sharp while the rear sight's blur covered everything else there. The rear sight's blur now
  spreads over the front sight and its edge alike.

## [1.5.0] - 2026-12-01

### Changed
- **The scope costs little more than the game's own.** With the scope surroundings on, the game
  draws the magnified view only inside the eyepiece instead of across the whole screen, where the
  surroundings cover it. Down the Dart Rifle's scope that took a frame's GPU time from 3.35 ms to
  2.54 ms on an RTX 4060 Ti at 1080p, against the game's own scope's 2.46 ms. Nothing looks
  different.
- **The gun stays low after a sprint.** It no longer comes up by itself when the sprint ends: it
  stays low until you fire or aim. Right as the sprint ends it still takes a moment before it fires
  or aims, longer the heavier it is; after that, fire or aim works at once and the gun comes up as it
  does. A gun you switch to comes up as the game draws it, and so does the gun after a heal or a
  load. The switch is now called Gun low after sprint.

### Fixed
- **A heal straightens you up.** Leaning into a syringe or a critical heal left its animation off to
  the side. The lean now eases back upright as a heal starts.
- **Mounted guns keep your hands on them.** Turning on a mounted gun, your hands trailed the turn as
  they do with a gun of your own, and close to sandbags or a vehicle's body the gun near walls pulled
  them away from it. Both leave mounted guns alone now.
- **Hands stay on the wheel and the map stays in view.** At the wheel the gun near walls pulled your
  hands off it, and with the map out it pushed the map down out of sight as you looked down at it.
  It now moves only a gun in your hands.

## [1.4.0] - 2026-11-21

### Changed
- **Being hit darkens the whole view.** A hit dims the whole screen for about a second, as well as
  darkening the edges. The dark edges now follow the screen's sides instead of closing in as an
  oval, and they are lighter, start further out and are gone in 1.3 s instead of 2.5 s. The window
  has two new values for it: Whole view darkness and Whole view gone by.
- **A head hit punches the view** back and down, as a body hit does.

### Fixed
- **The monocular zooms with Iron sight zoom off.** Switching off the iron sights' zoom also took
  the monocular's zoom away.

## [1.3.0] - 2026-11-17

### Added
- **Lean**, on two new controls in Options > Controls under Movements: Lean left on Q and Lean
  right on E. The upper body slides out and bends to that side, so the eye comes about 25 cm past a
  corner, with the view, the arms and the gun, and shots leave from where the eye now is. Hold the
  key to lean while it is held, or tap it to lean until it is tapped again. Sprinting ends a lean,
  and a load, a vehicle or a mounted gun ends it at once.
- **The sway moves the aim.** The breath and a slow wander now move the view, the gun and the shot
  together, by about 0.2° down iron sights, 0.35° through a holographic sight and 0.7° through a
  magnifying scope, and the mouse corrects it as it would a real hand. Each breath draws in, lets
  out and rests calmly at the bottom: the moment to time a shot. Standing, the front sight wanders
  further off the mark than crouched.
- **Heart rate**, from 70 a minute at rest up to 170. It climbs as stamina runs down and jumps with
  a wound or a blast nearby. Each beat jolts the aim, and a racing heart breathes faster, sways
  wider and holds the breath for less. Down a magnifying scope a racing heart is heard faintly.
- **Stance.** Crouched and still, the sway is half what it is standing still. On the move it grows
  and runs faster: crouched as much as standing still, standing twice that.
- **Hold breath** on the Dart Rifle, the M1903, the Dragunov and the AS50: hold sprint down the
  scope and the breath settles and the aim steadies, for 4 s with a calm heart and 2 s with a racing
  one, heard drawn in and let out. Those four scopes sway twice as far when the breath is not held.
- **Gun near walls.** A gun that would reach into a wall swings down out of it, the view staying
  where it is, and does not fire until it is back up. The sights come back by themselves if the aim
  key is still held. It waits for the way to stay clear before it comes back up, so something
  swaying at the edge of its reach, like a tree trunk in the wind, doesn't shake it up and down.
- **Inertia.** The arms slide and point behind the look as it turns, sideways and up and down, twice
  as far as the game's own sideways slide, which this replaces, and come back as slowly as the gun
  is heavy, slower still after a hard twitch. Down the iron sights the gun turns about its own
  middle instead, the muzzle leading the turn and the stock trailing. A scope's eyepiece lags the
  same way.
- **Gun up after a sprint.** The gun is carried lower in a sprint and takes a moment to come back
  up after it, longer the heavier it is; until then it doesn't fire or aim.
- **Getting going.** A walk takes half a second to reach its pace and a sprint a second and a half
  to reach its top. The top speeds and the jump are the game's.
- **Recoil that stays.** Each shot kicks the aim up by the game's own amount, and it stays there
  until you pull it down, instead of dropping back once you stop firing. The first two kicks of a
  burst are light, so its first three shots land together. Shotguns, launchers and mounted guns are
  as they were.
- **Full auto shakes the gun.** From the fourth shot of a burst the aim no longer climbs: the gun
  turns about its own middle at random, as two hands fighting to hold it, snapping a new way with
  each round at the gun's own rate of fire, and the shots go where it points. It is worst from the
  eighth shot until you let go or the magazine runs dry, most on the move, half that standing still
  and least crouched.
- **Full auto spreads.** From the fourth shot of a burst each shot strays a little further, up to
  eight shots' worth.
- **Shot shake.** Each shot kicks the view up and it springs straight back, as hard as the gun's
  real round pushes back, from the round Difficulty Overhaul gives each gun, or from the game's own
  kick without it. Firing full auto, the kick fades into a roll clockwise and back, which stops when
  the rounds do. Only the view moves. A scope's sight picture does not shake. The kick, the roll and
  the full-auto shake are set for each weapon in Aiming Overhaul's window in DevTools' overlay.
- **Steadier down the sights.** Half the sway is left down the sights, standing and crouched, each
  set in the same window.
- **The operation manual tightens the iron sights.** With a gun's manual its random spread down the
  iron sights is half the game's standing and a quarter crouched; without it, the game's.
- **Dirt in the eye.** A round landing in the dirt, sand, stone or wood by your face, your own
  included, throws dirt in your eye: big, dark, blurry blobs on that side, darker where they
  overlap, with the view blurred around them, gone in a few seconds. How big, dark and blurred, how
  long it lasts and how near it has to land are set in the same window, which can also throw some
  to try it.
- **Being hit.** A hit on the body punches your view back and tips it down, and the edges go dark
  for a couple of seconds, fading in smoothly from a third of the way out. A hit on the head
  darkens the edges as hard as the hardest body hit, and at once you see double, the second image
  fading slowly. The harder the hit, the more of it. How far and how long each lasts is set in the
  same window, which can also show a hit to try it.
- **Health in the picture.** Three full health bars still count as healthy. Into the third bar the
  picture loses some of its colour; into the second, more of it, with light grain and a slight
  glow; into the last, it is black and white, grainy and glowing. Each fades into the next over a
  second, and back as you heal. Its looks are set in the same window, which can hold a level to try
  it.
- **Scopes on the Carl Gustaf and the crossbow.** The Carl Gustaf's sight shows its M4 range and
  lead marks in a thick eyecup, with no black mount below it; the launcher's barrel shows right of
  it instead, black and out of focus. The DLC crossbow gets the hunting duplex, and its breath can
  be held like the sniper rifles'.
- **Tracers by cartridge.** Soviet rounds' tracers, from the PKM, burn green; NATO rounds' burn
  orange-red. The core keeps the round's colour instead of washing out to pale yellow. A ricochet
  keeps its round's colour. A modded gun picks green with `AimingOverhaul.SovietTracer` in its
  weapon data.
- **A muzzle light that reaches.** A shot lights the walls and ground up to 5 m away, two and a half
  times as far as the game's.
- **A muzzle flash per gun.** Each gun's flash, yours and the soldiers', is sized to its round, its
  barrel and its muzzle: flash hiders break it into prongs, short barrels and big rounds throw a
  bigger ball, and the AS50 and M2 the largest. The Dragunov and M1903 now flash. Every flash lasts
  as long as the game's.
- **On the test range too.** Every gun change the mod makes reaches the guns of DevTools' test range.
- **The window** is in DevTools' overlay when DevTools is installed. Its values are kept in
  `bin\aiming-overhaul.ini`, which can be edited without it.
- **Hold breath**, **Gun near walls**, **Inertia**, **Gun up after sprint**, **Recoil that stays**,
  **Shot shake**, **Dirt in the eye**, **Being hit** and **Health in the picture** switches in the
  Mod Configuration menu.

### Changed
- **Needs JackAll 1.8.0 or the Vortex extension 0.7.0**, which merge the HUD's parts, the game
  modes config and the particle effects with other mods'.
- **Needs FCSE 1.5.0.** Built for its plugin API 10; an older FCSE leaves this mod unloaded and says
  so in `fcse.log`.
- **Interact moves to F, throw grenade to G and next throwable to T** by default, to free Q and E
  for the lean. All three can be rebound. Leaving a vehicle or a mounted gun and healing a downed
  buddy go to F with them. The machete finish and the watch stay on E and Q, which the game never
  lets be rebound.
- **Tracers as real belts are linked.** One round in five from the M249 and the mounted M249s and
  M2s, one in four from the PKM, where every third and second round were tracers. The Dragunov and
  the AS50 fire none: a marksman loads plain rounds.
- **No random spread down the AR-16's and the MGL-140's scopes**, so a scoped shot goes where the
  reticle is, as it already did on the sniper rifles.
- **No red marks pointing to whoever hit you, and no red flash around the edges.**
- **The scope lags behind the look as it turns,** and its shadow shows on slow turns too, deeper on
  fast ones.
- **The view around a scope eases out of focus** as the scope comes up, instead of at once.
- **The breath and heartbeat on sound ids of their own, from 0x00FB0000,** out of Sound Overhaul's
  block. They sound the same.

### Fixed
- **Works under dgVoodoo and DLSS injectors.** Under dgVoodoo, which the DLSS 5 injector needs to
  run Far Cry 2, the scope picture, eyepiece, scope shadow, gun blur and the tracers' look were
  missing. Aiming Overhaul draws through the game itself instead of hooking Direct3D, so they are
  there too.

## [1.2.0] - 2026-10-15

### Added
- **Iron sight zoom** in the Mod Configuration menu. Switched off, the view no longer zooms in
  down a gun's iron sights; scopes still magnify. On by default, as the game has it.

## [1.1.0] - 2026-10-09

### Changed
- **Needs FCSE 1.4.0**, rebuilt for its new plugin interface. Older FCSE no longer loads it.
- **The reticles are PNG files** beside the plugin, in `bin\plugins\aiming-overhaul\reticles\`,
  so one can be replaced by overwriting it, and a weapon's data can name an image of another mod's.
- **Scopes are weapon data.** How each scope is drawn, its reticle, rim, lens and how far the eye
  comes to it, is now set on the weapon in the mod's data, and the mod finds the scope in the
  weapon's own mesh instead of recognising each rifle's model. A weapon mod can give its own gun a
  scope the same way.

## [1.0.0] - 2026-10-06

### Added
- **Sway down the iron sights.** The eye drifts a couple of millimetres off the gun and rises and
  falls with a slow breath, so the rear and front sights drift out of line as on a real gun. Shots
  still go where the game sends them.
- **A blurred gun down the iron sights.** The eye focuses on the front sight and the rest of the
  gun goes out of focus by how far it is from it, the rear sight most. It holds through fast turns.
  A pistol's sights are too close together to blur.
- **Scopes seen from the eyepiece.** Instead of a long tube, every scope is a black, out-of-focus
  eyepiece spanning 80% of the screen, with the zoomed view filling its opening. The view inside is
  seen through glass, bowing and fringing slightly toward the rim, and the scope trails the look a
  little and kicks back with each shot.
- **New reticles**: a hunting duplex on the Dart Rifle and the M1903, a PSO-1 with its rangefinder
  on the Dragunov, a red tactical mil-scale on the AS50, and a lit holographic chevron on the AR-16
  and the MGL-140 that burns brighter inside its strokes and glows past them.
- **The world around a scope**, at your normal field of view and slightly out of focus, as with both
  eyes open. The magnification is there at once inside the eyepiece, so the view no longer zooms as
  the scope comes up, and the game's radial blur around scopes is left out.
- **A scope shadow**: a soft dark crescent comes in from the eyepiece's rim on a fast turn.
- **Tracers** from the M249, the PKM, the Dragunov, the AS50 and the mounted machine guns, your own
  shots included: bright orange streaks at 350 m/s, smooth at any angle and visible however far
  off. One in six glances off where it lands, up into the air.
- **A switch for each** in the Mod Configuration menu.
- **Weapon data that merges.** Which guns fire tracers, how fast they fly and the scopes' iron-sight
  effect are set as weapon data, so other weapon mods merge with it field by field, and a clash on
  the same field is reported by the installer.
