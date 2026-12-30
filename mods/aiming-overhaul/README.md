# Aiming Overhaul

An FCSE plugin, with weapon and player data and controls, for how the player aims and moves: sway
and a blurred gun down the iron sights; a scope that shadows, is seen in its glass with the gun in
view, and has the world around it at the eye's own field of view; tracers; leaning, on two new controls; a gun carried
low in a sprint; and a player who takes a moment to get going. It owns
everything from the player's input to the shot leaving the gun, and nothing after: no damage, no AI.
Its weapon data sets only tracer and scope-effect fields, and gives each weapon entity data of the
plugin's own; its player data sets only how quickly a walk and a sprint get going. JackAll merges
both field by field with other mods' edits, reporting any clash.

## What it does

- **Sway.** The hands drift with a breath and a slow wander. Each breath draws in for 1.5 s,
  lifting the aim, lets out for 2 s, and rests for 1.5 s at the bottom, where the wander calms to
  under half: the moment to time a shot in. Down the iron sights the eye drifts about a millimetre
  off the gun with them. The rear sight is nearer the eye than the front one, so it
  moves further and the two drift out of line. Shots still go where the engine sends them: down the
  view, which is where the barrel points. Sights that have drifted out of line are wrong by the same
  angle as on a real gun. The breath and the wander also move the aim itself, view, gun and shot
  together, by about 0.16° down the iron sights, 0.18° through a holographic sight and 0.35°
  through a magnifying scope, standing still; the mouse corrects it as it would a real hand. How
  much of the sway is left down the sights, standing and crouched, is set in Aiming Overhaul's
  window in DevTools' overlay, half of it on both by default. Down a scope the eye does not
  drift off the gun, because it sits behind the lens, but the aim still wanders under the reticle.
- **Sights fitted by Weapon Customization.** With Weapon Customization, the gun in hand's data is
  read again each time it changes a sight, so the scope, breath, weight and recoil follow it.
  A gun's sight picture is its part named `SCOPE_HI`, drawn by that part's own nearest-detail name,
  so a copy of the scope on another gun is drawn as the original is. `AimingOverhaul.Holo` 1 is a
  sight seen through: no lens, no sight picture swap, no surroundings view and no shadow, the
  gun stays drawn and the gun blur and sway work as down iron sights. Its lit reticle, a red dot
  3 minutes across and never under 4 pixels (`red-dot.png`, an image 16 minutes across), is drawn
  at the middle of the view, where a
  first-person shot goes, so sway and the gun's swing move the window and the dot stays on target,
  and only inside the sight's window, `AimingOverhaul.HoloWindow.X`, `.Y`, `.Z`, `.HalfWidth` and
  `.HalfHeight`, the opening in the gun's model space in metres, which is projected with the world
  matrix its `HOLO` part is drawn with. `AimingOverhaul.SightPitch`, in degrees, positive turning
  the muzzle down, is how far a gun's iron sight line rises from the rear sight to the front one:
  down the iron sights the arms and gun are turned about the eye by that angle, by how far the sights
  are up, so the line lies along the view. `AimingOverhaul.SightYaw`, in degrees, positive to the
  right of the view, is the same sideways: the arms and gun are turned left by it. Without Weapon
  Customization nothing changes.
- **Heart rate.** The heart beats at 70 a minute at rest and up to 170. It climbs over a few
  seconds as stamina runs down, higher while sprinting, and comes back down as the stamina does,
  at rest soon after it is full. It jumps with a wound by as much as the health lost and while a
  blast nearby shakes the camera, and that settles back over about 20 s. Each beat jolts the aim up
  a little, more as the heart races, and a racing heart breathes up to twice as fast with a quarter
  of the rest, sways up to 60% wider, and holds the breath for as little as half as long. Down a
  magnifying scope a heart past 130 a minute is heard faintly, and it fades out as the heart slows,
  silent below 80; iron sights and the holographic sights never hear it.
- **Stance.** Crouched and still, the sway, heart jolts included, is half what it is standing still,
  and down the iron sights the aim's wander under a third of it, so standing the front sight never
  quite settles on the mark. Moving, crouched sways as much as standing still and standing twice
  that, and the wander runs up to twice as fast, eased in from a creep, which still counts as still,
  to 1 m/s, a crouched walk down the sights. Crouched and still a wound's or a blast's share of the heart settles
  twice as fast, crouched and moving it holds where it is, and walking upright keeps the heart a
  little up. A lean keeps the stance it leans
  from, and nothing counts as resting the gun.
- **Hold breath.** With a magnifying scope, on the Dart Rifle, the M1903, the Dragunov, the AS50 and
  the crossbow, though not the Carl Gustaf, holding sprint down the scope holds the breath instead
  of sprinting: the breath settles to the
  bottom of its rest within half a second and stays there, and the wander eases to a sixth of
  itself, for 4 s with the heart at rest and 2 s with it racing. Held longer, the hands shake
  harder, up to two and a half times the wander, until it is let go. After a hold the sway is up to
  half again as large while the breath comes back, which takes 3 s from empty, and the next hold
  waits until half of it is back. The breath is drawn in as the hold begins and let out as it ends
  or the breath runs out, whichever comes first, lightly with more than half the stamina left and
  harder below, and while it is in each beat of the heart is heard. Down those scopes the sprint key
  does nothing else; down any other gun's sights it does what the game does.
- **Lean.** Lean left or Lean right slides the upper body 10 cm to that side and bends
  it 15° from the lower back, over a quarter of a second, so the eye moves out about 25 cm. The
  head, the view, the arms and the gun go with it, and shots leave from where the eye now is. Held, the key leans for as long as it is held;
  tapped, let go within a quarter of a second, it leans until it is tapped again. The other key
  leans the other way instead. Sprinting ends a lean, and a load, a vehicle or a mounted gun ends it
  at once.
- **Gun near walls.** A gun that would reach into a wall, within 0.8 m of the eye, swings down out
  of it, by up to 34° as the room ahead shrinks by another 0.5 m, while the view holds still.
  Swung most of the way down, past nine tenths, it lets go of the sights and does not fire, until it
  is back above seven tenths; then the sights come back by themselves if the aim key is still held.
  It comes back up only once there has been 10 cm more room than it went down for, for 0.4 s, and
  then over 0.3 s, so a trunk or a branch swaying at the edge of its reach does not shake it.
- **Inspect pose.** While Weapon Customization's accessory selector is open (its message
  `AimingOverhaul.Inspect`, one byte, 1 open and 0 closed) the arms and gun ease, over 0.35 s up and 0.25 s
  down, into a pose that holds the gun across the view, muzzle left, its left side and top toward the eye:
  turned 1.2 rad about its own middle, pitched up 0.15 rad, rolled 0.4 rad toward the eye, and moved 3 cm
  right, 8 cm out and 6 cm up. The shoulders stay where the animation holds them and each arm bends at
  the elbow to keep its hand on the gun, the elbow on the side the animation bent it to and the
  forearm's twist bones sharing the wrist's roll (`src/body.cpp`, the arm's reach); the shoulder comes
  along only past 98% of the arm's length. While it is up or coming down the gun neither fires nor aims, as at a wall,
  and the game's own idle animation, which would turn the gun over underneath the pose, is held off. The
  numbers are constants at the top of `src/inspect.cpp`. Without the message nothing changes.
- **Inertia.** The arms slide and point behind the look as it turns, sideways and up and down: left
  as it turns right, down as it pitches up. At 126° a second they slide 2.2 cm, twice the game's own
  sideways slide, which this replaces, and point the gun 4° behind, 8° at the most. They follow the turn and come back by the gun's weight,
  easing over 0.2 s for a 1 kg pistol up to 0.6 s for a 7.5 kg PKM, and up to half again as slowly
  after a hard twitch, which is forgotten over a second. Down the iron sights the gun turns about its own middle instead,
  its muzzle leading the turn and its stock trailing, 1.5° at 126° a second and 4° at the most, by
  the same easing.
- **Guns held alike.** The eye stays where the game puts it, and each gun's arms and gun are moved
  from the game's own hold toward the eye and up, by values of the gun's own in the window below: at
  the hip, down the irons, down a holographic sight on top of the irons' values, and the eye's place
  behind a scope's lens, nearer or farther. The gun goes from the hip's place to the sight's in one motion with the
  game's own raise, arriving with it, and the places themselves ease to a new gun's as it is drawn. A gun with no place of its own in the table starts as the game holds it.
  Down a scope the arms are held to the scope, so only the eye's place moves.
- **Stance dip.** Walking is the game's own animation. A crouch dips the gun 1.5 cm and
  tips it down, over about 0.4 s, and a stand lifts it 6 mm and settles. It does this at the hip,
  down the iron sights and down a scope, where the eye leaves the scope's exit pupil with the
  gun and the picture flickers at its edge. Stance sway in the window scales it.
- **Focus.** Down the iron sights alone, no scope and no holographic sight, the sprint action focuses:
  everything Hold breath does, the breath drawn and heard, the steadier aim, the heartbeat that
  shortens it and the sprint refused, and as it is held the view narrows to twice the hip view's
  magnification over 2 s and the edges of the screen darken, a third of the screen in, like a tunnel
  onto the sights, both easing back in half a second when it is let go or the breath runs out. A shot
  ends it, and it does not begin again until the sprint action is let go and pressed anew, so full auto
  never focuses; it is for the single aimed shot. Hold breath down a scope is as it was. The mouse turns slower as the view narrows. The Focus setting
  turns it off.
- **Gun low after a sprint.** A sprint carries the gun lower than the game does, and it stays low
  after the sprint until fire or aim is pressed; pressed during the sprint, they bring it up once
  the sprint ends. It takes 0.25 s and 0.03 s more for each kilogram it weighs to come up: 0.38 s
  for an AK-47, half a second for a PKM. The sprint and as long after it hold the gun: it neither
  fires nor comes to the sights, and the sights come up by themselves then if the aim key is still
  held. After that, fire or aim pressed fires or aims at once, the gun coming up as it does. A gun
  switched to, the map, a vehicle or a mounted gun puts it back up at once.
- **Getting going.** A walk takes half a second to reach its pace, not a seventh of one, and a
  sprint a second and a half to reach its top, not half a second, before it falls back to a run as
  the game's does. Walking out of a sprint, or into the sights' slower pace, slows over a moment.
  The top speeds and the jump are the game's. Letting go of every key still stops the player at
  once.
- **Recoil that stays.** Each shot kicks the aim up and a little to one side, and the aim stays
  there until you pull it back down. The game's own climb drops back to where the burst began once
  the shots stop; here it never does. The kick is the game's own for the gun, its wear and the
  sights: a new AK-47 climbs 0.6° a shot down the sights and 1.1° from the hip. The first two kicks
  of a burst are a quarter of that, so its first three shots land together. Launchers and mounted
  guns kick and come back as in the game. A shotgun's kick goes nowhere: the view neither climbs
  nor drops back, and only the shot shake's kick and the gun's knock below move it.
- **Full auto shakes the gun.** From the fourth shot of a burst the aim no longer climbs: the arms
  point the gun off it at random instead, as hands that can barely hold it, each round sending them
  somewhere new and the arms snapping there 50 ms after it, within an eighth of the time to the next round, so the shake keeps
  the gun's own rate of fire; each shot leaves where the gun points. How far grows with each shot to its most
  by the eighth, one and a half times the gun's kick on the move standing, about 0.9° down a new AK-47's sights, half that standing still and a quarter crouched still, as the sway has it, the gun turning about its own middle as two hands fight to hold it still, and stays there
  while the burst lasts. The view does not shake with it. When the trigger is let go or the magazine
  runs dry the arms come back onto the aim. Each gun shakes as hard as its round pushes against its
  weight, twice that for the Uzi and MAC-10 held in one hand, measured against the AK-47: the
  MAC-10 2.1 times as far, the Uzi 1.3, the MP5 0.7, the PKM 0.67 and the M249 0.28. Neither
  the sights nor crouching steady a gun held in one hand as they do one held in two: the Uzi and
  MAC-10 shake in full on the move from the hip, and half as far still or down the sights.
- **Full auto spreads.** From the fourth shot of a burst each shot strays further, by a quarter of
  the gun's kick more each time, up to eight shots' worth: down a new AK-47's sights, up to 1.2°
  more than its own 0.4°. Each gun's spread grows by the same share as its shake, so the Uzi
  sprays as wide as it shakes. A burst is shots less than a quarter of a second apart, so slower
  taps each start fresh.
- **Full auto pulls the gun back.** Each round of a full-auto burst pushes the gun and the arms a
  third of the way back toward the gun's most, so it is all the way back by the third round, and
  holds it there while the trigger stays down; when the burst ends it comes forward over 0.15 s. An
  AK-47 comes 3 cm back, the others by the same rule as the shake: the MAC-10 6.4 cm, the Uzi
  4 cm, the M249 under a centimetre. It is the same from the hip and down the iron sights, and
  the same however the player stands; down a scope the gun stays put.
- **Operation manual.** With a gun's operation manual, its random spread down the iron sights is
  half the game's standing and a quarter of it crouched: a new AK-47's 0.2° and 0.095° instead of
  0.4° and 0.38°. Without one, and from the hip, in the air or for recoil, it is the game's.
- **Dirt in the eye.** A round that lands within 3 m of the eye in ground, sand, mud, pebbles,
  concrete, tile or wood, the player's own as much as anyone's, throws dirt in it: two black,
  see-through, blurry blobs on the side it came from, the view blurred around them, bigger and
  darker the closer it landed, the largest half the screen's height across. Where blobs overlap
  they darken each other. They hold for 0.6 s and are gone in 3 s. Metal, water, glass, flesh
  and plants throw none. Only what the player sees changes; the aim does not.
- **Being hit.** A bullet, blast or blade that takes the player's health shows where it landed.
  The view punches back 8 cm and tips down 5°, peaking at 0.07 s and springing back; the whole view
  dims by up to a third, clearing within a second, and the edges go dark from half the way out,
  following the screen's sides, darkening to nearly black in the corners, held for half a second
  and gone in 1.3 s. On the head, the view dims and the edges go dark as from the hardest body hit,
  and at once the view is double, the second image a little to the side and fading out over 5 s. A
  hit taking half the player's health or more does all of it in full, a graze 0.4 of it; a
  shotgun's pellets count as one hit. A hit while the view is still dark from the last one darkens
  it from there, never clearing it first. The game's own hit sound and interface stay as they are.
  While a scope's sight picture is up the view is not punched. The game's red marks pointing to
  whoever hit the player, and its red flash around the screen's edges, are gone, whether this is on
  or off.
- **Health in the picture.** Three full health bars of the five still count as healthy. Once into
  the third bar the picture loses a third of its colour; into the second, two thirds, with light
  grain and a slight glow; into the last, it is black and white, grainy and glowing. The grain is
  soft, its specks about 3 pixels across at 1080p and eased into each other. Each look fades into the next over a second, either way, so healing
  brings the colour back the same way. The glow is the picture blurred wide and laid back over
  itself. It shows in vehicles too, from the health the last hit left. A hit's dark edges cover it.
- **Shot shake.** Each shot kicks the view up and it springs straight back, as hard as the round
  pushes whoever fires it: its projectiles' mass times their muzzle velocity, from the round
  Combat Overhaul gives each gun's archetype, easing off past 15 newton-seconds, the same from
  the hip and down the sights. Each kind of gun kicks its own way, and each weapon can be given
  values of its own:
  - Rifles, submachine guns, machine guns and sniper rifles: 0.07° for each newton-second, a short,
    sharp kick that starts 0.1 s after the shot and is back 0.1 s later: 0.26° for an AR-16, 0.38°
    for an AK-47, 0.51° for a PKM, 1.03° for an AS50.
  - Shotguns: 0.201° for each newton-second, back in 0.15 s: 2.07° for a SPAS-12.
  - Pistols, launchers and the rest: 0.149° for each newton-second, back in 0.4 s: 0.28° for a
    Makarov, 1.21° for an Eagle .50.

  Firing full auto, the kick fades out over the burst's first 0.11 s into a roll, clockwise and
  back, a whole cycle every 0.08 s, which stops as soon as the rounds do: 0.133° either way for each
  newton-second on the automatic rifles, submachine guns and machine guns, ±0.72° on an AK-47, and
  0.103° on the USAS-12. Each full-auto round also widens the field of view, most 0.03 s after it
  and back within about 0.17 s, as the stock rocks the shoulder: 1.5 % on an AK-47 and the others
  by their round's push alone, twice that held in one hand, since the body takes a round's whole
  push however heavy the gun: from 2.9 % on the USAS-12 and 2.1 % on the MAC-10 to 0.8 % on the
  MP5. Single-shot guns kick on every shot however fast they are fired, and each shot also knocks
  the gun and arms back and widens the view, in 0.03 s, coming back slower the harder the round
  pushes: the gun back by the push over the root of the gun's weight, the view by the push alone.
  A Makarov comes 1.6 cm back and the view 0.5 % wider, back in a quarter of a second; a Dragunov
  2.6 cm and 2 %, back in half a second; a SPAS-12 4 cm and 2.9 %; an AS50 5.6 cm and 4.8 %,
  back in a second. A gun that names no round, a launcher, the Dart Rifle,
  the crossbow, the flare gun or every gun without Combat Overhaul, kicks by the game's own
  recoil instead, counted as a push the way an AK-47's is, and knocks nothing back. The shots keep
  their line, so the sights stay on where a shot goes. A scope's sight picture does not shake or
  widen, and down a scope the gun's knock is not added to the pose, as the head rides back with the
  gun. The kick, its time and its delay after the shot, a single shot's knock,
  widening and comeback, the roll, its cycle and the fade into it, and full auto's shake, pull-back
  and widening, are set in Aiming Overhaul's window in DevTools' overlay, opened with
  Home, and kept in `bin\aiming-overhaul.ini`.
- **Gun blur.** Down the iron sights the eye focuses on the front sight, and the rest of the gun
  goes out of focus by how far it is from it, as through an 8 mm pupil: the rear sight most, and the
  blur spills a little past the gun's edge. The focus holds on the front sight while a fast turn
  swings the gun. It comes in with the game's own raise to the sights. A gun held far from the eye, like
  a pistol, has its sights too close together in dioptres for a blur you could see, and gets none,
  as a real eye nearly does.
- **Scope shadow.** The scope is seen as optics show it: the light reaches the eye through the scope's
  exit pupil, the bright disc its eyepiece throws a little behind itself, 6 mm across unless the
  gun's data says otherwise (`AimingOverhaul.ScopeExitPupil`, in millimetres), and the eye's pupil,
  4 mm, takes of it what it shares with it. A point of the picture at an angle off the axis arrives
  as a disc of the exit pupil's size that far to the other side of the axis, `d` times the angle's
  tangent, with `d` the eye's distance behind the exit pupil, 6 mm at rest and more the further
  back the eye is. The eye shifted to one side so meets the pupil fully on one edge of the lens and
  not at all on the other: a dark crescent comes in from the side the eye moved toward, the picture
  inside it as sharp as ever, and the further back the eye the faster the crescent grows to a ring
  closing in on a smaller picture. At the eye's place the picture is clear. While the scope is
  being raised its ocular, growing as the gun comes to the eye, shows only the dark tube; as its
  picture comes up the scope starts a few millimetres below the eye and rises, so the picture opens
  from one side. The reticle moves against the picture with the eye's offset, as a second focal
  plane scope set for 100 m shows. The Scope shadow setting turns all of that darkening off.
- **Scope inertia.** A scope held to the eye still lags: a spring settling in about 0.3 s holds it
  behind the look's turn, half a degree at 2 radians a second and 1.5 degrees at most, and behind the
  body's acceleration, 4 mm for a step of a metre a second, 6 mm at most, with none of the arms'
  animation, shake or drift. The picture shows where the scope points and its shots leave the
  eye's point on the scope's axis along it, through the reticle's centre, so they land on the reticle
  at any range, as a scope the gun moves freely does. Scope inertia in the window scales the lag.
- **Scope in the glass.** The engine draws a scope as a tube seen down its length, with the
  reticle and the zoomed view far at its end. Here the whole gun stays in full view, sharp or by Gun
  blur, as with the DLC crossbow's scope, and no dark shape is drawn around it: the gun and the arms stay drawn down a
  magnifying scope, at the aim's field of view, the hip view narrowed by the Aim zoom, and the scope's
  zoomed view shows only inside the scope's ocular, its rear lens, 35% of the screen's height on
  every scope, an apparent field of about 17 degrees. The eye sits on the scope's axis behind the
  lens, at the distance at which the lens fills that much; the gun comes along the view toward that
  place with the raise, the camera staying where the game has it, so the lens grows as the gun comes
  up and is already its size when the picture opens. Across the view the eye settles onto that place over a moment, the
  first time for each gun quickly and after that slowly, so a quick turn or a kick takes the lens off
  the eye for a moment. Along the view the gun is held at that distance every frame, so when a shot's
  animation throws the gun back, the head rides back with it. The gun's knock of a single shot is not
  added to the pose down a scope for the same reason. The gun and the scope's body are softly out of
  focus, the eye focused on the distance, by the same 8 mm pupil as the iron sights' gun blur; the
  Gun blur setting covers both. The lens is placed from the bindings the engine hangs the gun
  and the camera from, placed in the same posing, so it is on the scope's glass from the first frame,
  turning and leaned, and holds still far out in a world, where world places round to fractions of a
  millimetre. A sniper's scope, and every scope
  but the AR-16's, is held still to the eye: the arms add nothing of their own down it, no lead behind
  a turn, no shake of a burst, no swing at a wall, so the gun moves only with the scope's own lag, below,
  and the lens shows the zoomed view where the scope points, where a shot goes. The AR-16's scope
  (`AimingOverhaul.ScopeFree` 1, which Weapon Customization also sets for it on another gun) keeps
  the gun's own movement: in full auto the gun shakes, the lens slides off the eye and darkens, the
  picture in it shows where the scope points, and the shots leave along the scope's axis from the eye, through the reticle's centre,
  so the reticle stays on where they go.
  The reticle is an image with its centre on the lens's centre and its edge on the lens's rim:
  a hunting duplex on the Dart Rifle, the M1903 and the crossbow, the M4 sight's range and lead
  marks on the Carl Gustaf, a PSO-1 with its rangefinder on the Dragunov, a red tactical mil-scale
  on the AS50, and a holographic chevron on the AR-16 and the MGL-140. The holographic one is lit:
  its strokes burn toward a hotter shade of their colour inside and glow past their edges, adding
  light rather than covering. The view inside is seen through glass: lines bow slightly toward the
  rim, colours part there the more the scope magnifies, the rim darkens, and the coating tints it
  faintly, green on the AR-16's scope and orange on the MGL-140's sight (`ScopeTintR/G/B`). Weapon Customization's AR-16 scope on another gun shows its zoomed view in its glass as
  every scope does. The crossbow, whose mesh is one part with no `SCOPE_HI` and which the game aims
  as iron sights down the scope on its model, gets the lens once its sights are wholly raised. A
  laser down a scope shows its dot only through the lens, where the lens shows its spot; the beam
  is drawn from the gun as the gun is drawn. Any scope on a weapon without the plugin's lens data
  is drawn as the game draws it. The glass of every scope's front and rear lens is opaque, not the
  game's see-through glass: dark coated glass with a faint tint of its own colour and a faint
  reflection of the surroundings, so a scope at the hip is no longer hollow. It is data only, in `layer\mods\graphics\_materials\`.
- **Surroundings.** Around the lens the world is seen unmagnified, as with both eyes open, while
  the lens keeps the scope's magnified view. As the scope comes up the view eases, with the game's
  own raise, to the aim's field of view, which it reaches as the scope's picture comes up; the
  magnification comes in at once inside the lens when the sights are wholly raised, and the world
  around it, the gun and the second view are all drawn at that one field of view, so nothing jumps.
  The surroundings are evenly out of focus, as the other eye sees past a scope, by Surroundings blur,
  4 px of a 1080-line screen, and darkened by Surroundings brightness, 0.8, as the second view comes
  out brighter than the world as drawn: the view goes out of
  focus over Scope blur seconds from the aim press, 1.2 s, carried on by the surroundings once the
  lens opens, and comes back into focus over 0.3 s as the scope goes down. As the lens opens the
  last frame of the raise, held as a picture, fades into the half-size surroundings over 0.3 s, so
  the change in detail is not seen, and the world is not drawn a third time. The world outside the
  lens is hidden from the first zoomed frame on, the lens placed from the game thread's own find. The game's own radial blur toward the screen's edges is left out. The lens, the
  surroundings and the hidden depth are drawn for each frame by whether that frame draws the world
  zoomed (the gun's own projection, and the second view's field of view), not by the game's state,
  which runs a frame or two ahead of what is drawn. The surroundings are a second, cheaper view
  drawn by the
  engine's water reflection renderer, at that unmagnified field of view and half the screen's size
  with less detail; the engine draws the magnified view only where the lens shows it.
- **Tracers.** Only the belt-fed machine guns fire them, as their belts are linked: one round in
  five from the M249 and the mounted M249s and M2s, one in four from the PKM. The player's own
  shots are included, which the game never draws. A tracer flies at 350 m/s with a streak short enough to be seen crossing even a near
  shot, and some ricochet off where they land, anywhere from level to straight up and to either
  side, never back. The streak is drawn by a shader of the plugin's own: a glow with a hotter core,
  brighter than white so that it blooms, smooth at any angle, and a few pixels wide however far off
  it is. Its colour is the round's, core included: a NATO round's tracer burns orange-red, a Soviet
  round's, from the PKM, green. A ricochet keeps its round's colour.
- **Laser pointer.** A gun whose data has `AimingOverhaul.Laser` set to 1 (Weapon Customization
  sets it while a laser is fitted, with the emitter's place in `AimingOverhaul.LaserX`, `LaserY`
  and `LaserZ`, in the gun's model space) shows a red spot where its barrel points; with
  `AimingOverhaul.LaserGreen` 1 (Weapon Customization's Soviet guns) the spot, its light and the beam
  are green, one tint for the light and the shader's `c2`. The spot is one
  of the engine's own scene lights: a red spot light from the emitter along the gun's +y, 2.5 mrad
  across, casting shadows, so it lights the first thing in its way, grass blades as much as a wall.
  RealTrees are kept out of it: the engine lights a whole tree with any light whose cone touches
  the tree's bounds, so the light's group carries bit 8 beside the game's 0x80, and a hook on the
  engine's light picking (`FUN_10383900`) drops a light with that bit from a RealTree batch's
  draws, whose group mask has bit 3 (`docs/docs/engine-internals/entity-instancing.md`). Over it
  goes a glare where a ray along the barrel lands, up to 300 m: the real spot, 2 mm across plus
  0.5 mrad a metre, never under 5 px, washed out by what is behind it: the frame around it is read,
  and on a sunlit wall beyond a few dozen metres it is gone. Down the sights the glare and the beam
  are left out wherever the gun's depth, as drawn that frame, covers the pixel or the depth texels
  around it, so the gun hides the dot; down a scope whose picture is in its lens the lens decides. The light and the glare are at full
  strength out to 20 m and fall as the distance to the power -1.5 past it, so at night the dot is
  dimmer at 40 m, faint at 80 m and nearly gone at 130 m. It has a faint speckle. A very faint beam
  runs from the emitter to the dot, day and night. While it is on, a shot leaves the muzzle along the
  barrel with the game's spread on top, in place of the lean's and the recoil's own bend of it.
  Without the key nothing changes.
- **Muzzle flash.** A shot's light reaches 5 m, two and a half times the game's, so it lights the
  walls and ground around the shooter. Each gun's flash, as the player and as anyone else sees it,
  is sized to its round, its barrel and its muzzle: the M16's birdcage and the FAL's, G3's and
  Dragunov's flash hiders break it into prongs, as the M249's and PKM's do; the .45s, the Desert
  Eagle and the cut barrels of the sawed-off throw a bigger ball than the 9 mm guns; the AS50's
  brake and the M2's .50 BMG throw the largest; the Dragunov and M1903 flash, where the game shows
  only smoke. Every flash lasts as long as the game's.

The eye is moved through the camera's positional offset, the one the recoil kicks, and every gun's
sights eased to the hip view narrowed by the Aim zoom, a scope's zoom held back until its sight picture is up,
in `src/engine/aim.cpp`; where each gun is held is `src/place.cpp`, moving the arms and gun. The aim's wander is added
to the look the input builds each frame, in `src/engine/look.cpp`; the breath is `src/breath.cpp`,
and the sprint it holds is refused in the input listener, in `src/engine/sprint.cpp`. A lean is
`src/lean.cpp`, bending the body's bones each time the engine poses them, in `src/body.cpp` through
`src/engine/skeleton.cpp`, and rolling the view and moving the eye with the head in
`src/engine/aim.cpp`; a shot is moved with the eye in `src/engine/shot.cpp`. The gun near walls is
`src/wall.cpp`, casting a physics ray in `src/engine/ray.cpp` and refusing the shot in
`src/engine/fire.cpp`; the gun after a sprint is `src/ready.cpp`, refused the same way. Both swing
the gun down in the same pass that bends the lean, which turns the arms' bones; how long the gun
takes to come up after a sprint is by the weight `src/weight.cpp` reads. The arms' slide
behind the look's turn, `src/inertia.cpp`, moves them in the same pass, the game's own sideways
slide handed to the animation as nought in `src/engine/turn_slide.cpp`. The recoil is
`src/recoil.cpp`: each of the player's kicks is taken from the game before the game blends it in,
in `src/engine/kick.cpp`, added to the look in `src/engine/look.cpp`, and a burst's shots stray in
`src/engine/shot.cpp`. The operation manual is `src/manual.cpp`, on the accuracy bonus asked for
there. The guns that keep the game's recoil have `AimingOverhaul.RecoilReturns` on
their archetype, and the shotguns, whose kick is dropped, `AimingOverhaul.RecoilDropped`, both
written by `data\fragments.py`. The shot shake is `src/shot_shake.cpp`, struck by
the same kicks and turning the view through the camera's angular offset in `src/engine/aim.cpp`;
its knock of each shot moves the arms in the same pass as the lean;
the round's push is read from the weapon's `Cartridge.*` entity data in `src/cartridge.cpp`, and
whether a gun fires full auto is the engine's own answer, read in `src/engine/fire.cpp`. Each weapon's
values, the window and its file are `src/tuning.cpp`, drawn through DevTools' overlay API. Dirt in the
eye is `src/dirt.cpp`, from each bullet's impact as the engine spawns its puff, in
`src/engine/impact.cpp`, drawn over the finished frame with `src/shaders/dirt.fx`. Being hit is
`src/hit.cpp`, from the player's damage as the engine deals it, in `src/engine/damage.cpp`; its punch
goes through the same camera offsets, and the rest is drawn over the finished frame with
`src/shaders/hit.fx`, the double image from a frame copy. Full
auto's arms shake and pull-back are `src/recoil.cpp`, moving the arms in the same pass as the lean
and bending the shot to where they point; its widening is the shot shake's, applied where
`src/engine/aim.cpp` works the field of view out again. The health's look is `src/health.cpp` with `src/shaders/health.fx`,
fed by each frame on foot and by the damage hook. The blur
draws the gun's own
depth pass a second time into a depth texture of its own, in `src/engine/weapon_draws.cpp`, and the
blur and the scope shadow draw at the end of the pass the gun's colour is drawn in, before the
bloom, in `src/blur.cpp` and `src/scope_shadow.cpp`; while a lens is up the blur focuses the gun on
the distance, and the shadow is drawn at the same point as the lens.
The lens is `src/eyepiece.cpp`. It settles the eye through the gun's `CameraOffsetIronsight` from the
gun's root matrix on the game thread, copies the zoomed world as the gun's colour pass begins,
before the surroundings are laid down, measures the lens from the gun as placed, and
draws it through the glass, `src/shaders/glass.fx`, at the end of the last pass with a first-person
draw, so it covers the model's own glass and reticle; the reticle goes over the finished frame. The
gun as placed is `src/gun_pose.cpp`: the skeleton hook (`src/engine/skeleton.cpp`) reports the
matrices the camera's and the gun's bindings are placed with, and the gun's root is its skeleton's
first node (`Skeleton::GunRoot`: on the gold AK-47, whose clips miss that node, `Weapon_Break`) on the gun's binding, off the camera by the binding's difference and the camera's offset,
kept for the camera it was found with. The holographic sight's window is placed from it too.
The engine's
`CFCXWeapon::ShowHiResScope` is hooked in `src/engine/hires_scope.cpp`, so a gun with a lens keeps
its parts drawn while the engine still treats the sight picture as up. `src/engine/weapon_draws.cpp`
draws the gun and arms at the aim's field of view under a zoomed world, scaling the projection's
x and y in the placing registers, and moves them along the view to keep the eye's distance; while a
lens is up the engine's own depth pass of the gun is skipped, so the world is shaded behind the gun
where the lens shows it. What the lens draws for a scope is its weapon's archetype's entity data,
read in `src/scopes.cpp`.
The reticles are plain PNGs beside the plugin,
`layer\plugins\aiming-overhaul\reticles\*.png`, installed into `bin\plugins\aiming-overhaul\reticles\`
and read in `src/engine/image_file.cpp`; replacing one replaces what that scope shows. The second
view is drawn in `src/engine/second_view.cpp` and laid down as the gun's colour pass begins, in
`src/surroundings.cpp`, which also hides the magnified view from the world's passes outside the
lens: at the gun's first depth draw it writes depth just behind the gun's squeezed range over the
screen, all but a hole around the view's middle as large as the lens last opened. The player's own tracers, a streak's length against its shot, and the
ricochets are in `src/tracers.cpp`, and the streak is drawn in `src/streak.cpp` with
`src/shaders/tracer.fx`, in the draws that bind the Direct3D texture the engine's tracer texture
resource holds. Which guns fire tracers, their speed and their streaks' longest length are weapon
data: `WeaponProperties` fragments under `layer\mods\`. The scopes the plugin draws lose the
engine's iron-sight effect and its random spread down the sights, so a scoped shot goes where the
reticle is: `src/sight_effects.cpp` takes both off while a gun with a drawn scope is in the
player's hands, and puts them back for the same gun on its iron sights or a holographic sight,
the stock values staying in the weapon's data. Each scope's reticle and lens:
`AimingOverhaul.Scope*` keys in a `CFCSEDataComponent` on its `weapons` archetype, the reticle as an
image path under `bin\plugins` in `ScopeReticle` with `ScopeReticleLit` for one lit from within,
`ScopeOcularX`, `ScopeOcularY` and `ScopeOcularZ` the ocular's centre in the gun's model space in
metres, +y toward the muzzle, and `ScopeOcularRadius` its radius in metres (a scope without it has
no lens). A holographic sight has
`AimingOverhaul.Holo` and `HoloWindow.*`. A scope the gun has no sight picture of its own for has
`ScopeBorrowed` 1, and shows in its lens even with Scope in the glass off. Where nothing can be drawn on
the gun, on Direct3D 10 or once the device refuses the gun's depth, scopes are the engine's own, and the
message `AimingOverhaul.SightsDrawn`, one byte, tells Weapon Customization so, 1 while sights can be drawn
and 0 while not, sent the first time and on each change. A gun
whose breath can be held, and whose scope sways harder, has `AimingOverhaul.HoldBreath` set to 1
there, and every weapon has its weight in kilograms, `AimingOverhaul.Weight`; a weapon without one
weighs 3.5. A gun that fires Soviet rounds has `AimingOverhaul.SovietTracer` set to 1, and its
tracers burn green; without it they are NATO's, orange. The plugin follows each tracer back to the
fire strategy that added it and that strategy's weapon, and builds a Soviet round's streak with its
vertex alpha at 0.5, which the shader tells it by. All of it is written by `data\fragments.py`, for
the campaign's libraries and the test range's. The muzzle light's reach is `fRadius` in the
`DefaultMuzzleFlashManager` block of `gamemodesconfig.xml`, a fragment under `layer\mods\engine\`;
the game throws one light, the same for every gun. Each gun's flash is a particle system of its own,
first and third person, in each world's particle library and the DLC's, with depload entries that
load it, written by `data\flashes.py`; the guns' weapon properties name them. How quickly a walk speeds up and slows down
is the player archetypes' `fWalkingAcceleration` and `fWalkingDeceleration`, and a sprint's speed
over time is `Curves.Locomotion.Sprint`, both fragments under `layer\mods\` written by
`data\movement.py`. The breaths are the game's own stamina breathing,
cut into inhales and exhales by `data\breath.py` into four banks, `layer\mods\soundbinary\00fc0b*.spk`,
played in `src/breath.cpp` through `src/engine/sound.cpp`. The direction marks and the red flash
are hidden by `hud.mgb` fragments per aspect and language under `layer\mods\ui\`, written by
`data\hud.py`. The
engine side is in
[first-person aiming](../../docs/docs/engine-internals/first-person-aiming.md),
[bullet tracers](../../docs/docs/engine-internals/bullet-tracers.md),
[muzzle flash](../../docs/docs/engine-internals/muzzle-flash.md) and
[presenting a frame](../../docs/docs/engine-internals/presentation-and-input.md).

## Requirements

FCSE 1.5.0 or later.

## Controls

Two new controls, rebindable in Options > Controls under Movements: **Lean left** on Q and **Lean
right** on E. To free those keys the defaults move: interact to F, throw grenade to G and next
throwable to T, leaving a vehicle to F with Exit vehicle, and leaving a mounted gun and healing a
downed buddy to F with interact, each following its control when rebound. E and Q stay as the
game had them where the game never lets them be rebound: the machete finish and the watch.

## Settings

On the plugin's page in the Mod Configuration Menu, stored under `[AimingOverhaul]` in
`bin\fcse.ini`:

| Setting | Values | Default |
|---|---|---|
| Sway | Yes / No | Yes |
| Hold breath | Yes / No | Yes |
| Focus | Yes / No | Yes |
| Gun near walls | Yes / No | Yes |
| Inertia | Yes / No | Yes |
| Guns held alike | Yes / No | Yes |
| Gun low after sprint | Yes / No | Yes |
| Recoil that stays | Yes / No | Yes |
| Shot shake | Yes / No | Yes |
| Dirt in the eye | Yes / No | Yes |
| Being hit | Yes / No | Yes |
| Health in the picture | Yes / No | Yes |
| Gun blur | Yes / No | Yes |
| Iron sight zoom | Yes / No | Yes |
| Scope shadow | Yes / No | Yes |
| Scope in the glass | Yes / No | Yes |
| Tracers | Yes / No | Yes |

With Sway off neither the eye nor the aim drifts, and there is nothing for the breath to steady.
With Hold breath off, sprint down the sights does what the game does with it. With Inertia
off, the arms slide behind a turn as the game has them, sideways only. With Guns held alike off, each
gun is held where the game's animation holds it. With Gun low after sprint off, the gun comes up, fires and aims as soon as the sprint ends,
as in the game. With Recoil that stays off, the game's recoil comes back as it was and a
burst no longer spreads, shakes or pulls the gun back. With Shot shake off, the view holds still as the gun fires. With Dirt in the eye off, no round throws dirt. With Being hit off, a hit shows only what the game shows. With Health in
the picture off, the picture keeps its colour at any health. How quickly the player gets going is the player data's, and stays. With
Iron sight zoom
off, the view keeps its field of view down a gun's iron sights and a holographic sight; a scope
still eases to the aim's, and the monocular still magnifies. With Scope in the glass off, a scope shows the game's own sight picture, the gun and arms
hidden, and zooms in as the game does. With Tracers off, the player's shots leave none again, none ricochets, and they are drawn as the game
draws them. Which guns fire them and how fast they fly are the weapon data's, and stay; so does the
scopes' lost iron-sight effect, whatever the scope settings. A scope's effect and spread are off
in code, with the scope, not in data.

With DevTools installed, its overlay has an Aiming Overhaul window, which sets the sway down the
sights, dirt in the eye, being hit, the health's look, and where each weapon sits at the hip and down
each sight and its shot shake, while the
game runs and keeps them in
`bin\aiming-overhaul.ini`, read at launch; delete the file for the defaults. Two checkboxes at its
top hold the gun still while it is set up, for the session only: Sway, the menu's own switch, and
Idle inspection, off holding back the game's look over the gun when the player stands still.

| Down the sights, every weapon | Unit | Default |
|---|---|---|
| Sway standing | share of the sway left down the sights standing | 0.5 |
| Sway crouched | share of it left crouched, on top of the stance's own half | 0.5 |
| Aim zoom | how many times narrower the view is down every sight than at the hip | 1.10 |
| Scope blur | seconds the world around a scope's lens takes to blur from the aim press | 1.2 |
| Surroundings blur | how far the world around a scope's lens blurs, in pixels of a 1080-line screen | 4 |
| Surroundings brightness | how bright the world around a scope's lens is against the world as drawn | 0.8 |
| Scope inertia | how much a scope held to the eye lags the look and the body, 0 for none | 1 |
| Focus zoom | how many times the hip view's magnification focusing narrows the view to | 2.0 |
| Focus time | seconds focusing takes to narrow the view and darken the edges | 2.0 |
| Focus darkness | how dark the edges get focused, nought to one | 0.9 |

| Moving, every weapon | Unit | Default |
|---|---|---|
| Stance sway | how much a crouch or a stand dips it, 0 for none | 1 |

| Dirt in the eye, every weapon | Unit | Default |
|---|---|---|
| Dirt size | the largest blob across, a share of the screen's height | 0.5 |
| Dirt darkness | how dark it is in its middle, nought to one | 0.7 |
| Dirt blur | the blur around it, in pixels of a 1080-line screen | 10 |
| Dirt clears in | seconds until it is gone | 3 |
| Dirt thrown from | metres from the eye a round has to land within | 3 |

Throw dirt, under them, throws it as a round landing a metre to the right would.

| Being hit, every weapon | Unit | Default |
|---|---|---|
| Punch back | metres the eye is pushed back at the punch's peak | 0.08 |
| Punch tips down | degrees the view tips down at its peak | 5 |
| Punch peaks after | seconds from the hit | 0.07 |
| Vignette darkness | how dark it gets, past one black sooner | 0.98 |
| Vignette reach | how far in from the corners the dark comes, a share of the way to the middle | 0.46 |
| Vignette gone by | seconds after the hit | 1.3 |
| Whole view darkness | how dark the whole view goes, one black | 0.35 |
| Whole view gone by | seconds after the hit | 1 |
| Head: double image apart | pixels of a 1080-line screen | 40 |
| Head: double image gone by | seconds after the hit | 5 |

Hit the body and Hit the head, under them, show a hit there as hard as the hardest.

| Health in the picture, every weapon | Unit | Default |
|---|---|---|
| 3 bars: colour | the colour left, nought to one | 0.67 |
| 2 bars: colour | the colour left | 0.33 |
| 2 bars: grain | the grain's strength | 0.04 |
| 2 bars: glow | how much of the blurred picture is laid back over it | 0.2 |
| Last bar: colour | the colour left | 0 |
| Last bar: grain | the grain's strength | 0.12 |
| Last bar: glow | how much of the blurred picture is laid back over it | 0.5 |
| Fades from one to the next over | seconds | 1 |

Show, under them, holds a level whatever the player's health, until Health is picked again.

Each weapon has a section of its own. Its Weapon list holds every weapon the player can
hold, variants under their weapon, and Other weapons for the rest. It moves to the weapon in hand each
time that changes, and any other can be picked. Under the sliders it names the weapon in hand's
round and its push, and what its last shot shook.

| Slider | Unit | Rifles, SMGs, MGs, snipers | Shotguns | Pistols, launchers, the rest |
|---|---|---|---|---|
| At the hip: Closer, Up | metres the arms and gun move toward the eye and up from the game's hold, the eye where the game puts it | each gun's own | the same | the same |
| Down the irons: Closer, Up | the same down the iron sights, Up in fine steps | each gun's own | the same | the same |
| Down the holo: Closer, Up | added to the irons' values down a holographic sight | each gun's own | the same | the same |
| Down the scope: Closer | metres the eye sits nearer the lens than its eye relief | each gun's own | the same | the same |
| Single shot kick | degrees per newton-second | 0.07 | 0.201 | 0.149 |
| Single shot time | seconds until the view is back | 0.1 | 0.15 | 0.4 |
| Single shot delay | seconds from the shot until the kick starts | 0.102 | 0.1 | 0.1 |
| Single shot kickback | metres a single shot knocks the gun back | 0 | 0 | 0 |
| Single shot view widening | percent wider a single shot makes the field of view | 0 | 0 | 0 |
| Kickback comeback | seconds a single shot's knock takes to come back | 0.18 | 0.18 | 0.18 |
| Full auto roll | degrees either way per newton-second | 0.133 | 0.103 | 0.103 |
| Full auto roll cycle | seconds for a roll clockwise and back | 0.08 | 0.08 | 0.08 |
| Kick to roll fade | seconds of a burst over which the kick gives way to the roll | 0.11 | 0.11 | 0.11 |
| Full auto shake and spread | how far the arms point the gun off at the most, in times the gun's kick; the spread grows by the same share | 1.5 | 1.5 | 1.5 |
| Full auto pull-back | metres the gun comes back at the most | 0.03 | 0.03 | 0.03 |
| Full auto view widening | percent wider each round makes the field of view | 1.5 | 1.5 | 1.5 |

The full-auto guns start from values of their own for the last three: the shake and pull-back by
their round's push over their loaded weight, the widening by the push alone, each twice that held
in one hand, against the AK-47's:

| Gun | Shake | Pull-back | Widening |
|---|---|---|---|
| MAC-10 | 8.8 | 0.064 | 2.1 |
| Uzi | 3.5 | 0.04 | 1.6 |
| MP5 | 2.4 | 0.021 | 0.8 |
| AK-47 | 1.5 | 0.03 | 1.5 |
| FAL | 1.7 | 0.037 | 2.0 |
| AR-16 | 2.0 | 0.022 | 1.0 |
| G3 | 2.4 | 0.033 | 1.7 |
| M249 | 0.3 | 0.008 | 1.0 |
| PKM | 0.6 | 0.02 | 2.0 |
| USAS-12 | 0.8 | 0.041 | 2.9 |

The shake is in times the game's own kick, which is small on the submachine guns, so theirs is the
larger number. The single-shot guns start from their own kickback, widening and comeback, as a
spring struck by the round's push: the kickback by the push over the root of the loaded weight,
the widening by the push alone, both against the AK-47's, the comeback 0.2 s and 0.035 s more for
each newton-second:

| Gun | Kickback | Widening | Comeback |
|---|---|---|---|
| Makarov | 0.016 | 0.5 | 0.27 |
| 6P9 | 0.012 | 0.5 | 0.26 |
| Star .45 | 0.027 | 1.0 | 0.33 |
| Eagle .50 | 0.042 | 2.4 | 0.52 |
| Homeland 37 | 0.044 | 2.9 | 0.64 |
| SPAS-12 | 0.04 | 2.9 | 0.64 |
| Sawed-off shotgun | 0.039 | 2.6 | 0.59 |
| Silenced shotgun | 0.038 | 2.5 | 0.56 |
| M1903 | 0.028 | 2.1 | 0.49 |
| Dragunov | 0.026 | 2.0 | 0.48 |
| AS50 | 0.056 | 4.8 | 1.0 |

## Building

```
.\build.ps1                                     # x86 release -> layer\plugins\aiming-overhaul\
.\build.ps1 -Install "C:\Games\Far Cry 2\bin"   # and build the layer into the game with jackall-cli
python data\flashes.py world1.xml world2.xml tmpla.xml dlc1.xml <their four deploads>   # the guns' flashes, see the script
python data\fragments.py world1.xml world2.xml dlc1.xml tmpla.xml   # rewrite the weapon data, see the script
python data\movement.py world1.xml world2.xml            # rewrite the player data, see the script
python data\breath.py <worlds soundbinary folder>        # rebuild the breath banks, see the script
python data\hud.py <common ui\localized folder>          # rewrite the HUD fragments, see the script
python data\lenses.py <game> <worlds _materials> <dlc1 entitylibrary _materials>   # the opaque scope glass, see the script
```

`fxc`, from the Windows SDK, compiles the shaders at build time. `-Install` builds the game's patch
from this layer alone, dropping any other layer built into it before.
