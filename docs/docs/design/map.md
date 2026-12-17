---
sidebar_position: 7
---

# The map

**Status:** designed 2026-11-07. The sheet is drawn: world 1 as a military topographic sheet with the
previous owner's notes, by `mods/map-overhaul`, and held in the game as **Built** lists. Marked
**(proposed)** are choices not yet agreed.

## The goal

- **A used military map someone gave you before the mission**, and no GPS.
- **Not a small rectangle in the hand.** The sheet is held open in both hands, and the player looks
  around past it at the ground it shows.

## Decisions

- **The sheet** (2026-11-06) is a NATO-style topographic sheet drawn from the world's own data:
  height-band tints, contours, white roads with bridges as part of them, buildings, grid and margin,
  faded a little on paper. Over it the previous owner's notes in blue ballpoint: a diamond and
  `G.P.` at each guard post, `S.H.` at safe houses, `A.D.` at arms dealers, bus stops, and the game's
  names for places with what is said of them. `mods/map-overhaul/README.md` has the details.
- **Held in two hands, open in full** (2026-11-07): the whole sheet, in 3×3 fold panels, so there is
  nothing to refold as the player moves.
- **No "you are here"**: the game's player arrow goes, and the player finds himself by the ground.
- **The sheet does not follow the camera up and down.** It stays level in front of the player and
  turns only with him, so he can look up past it at the hills around him while holding it.
- **Left mouse held: the camera moves in on the sheet**, and the mouse moves the view across it. It
  replaces left mouse's icon toggle.
- **Right mouse held: the monocular**, as now.
- **Two formats, folded and full** (2026-11-26): the map comes out folded down to the fold panel the
  player is in, about 1.3 km of ground; R opens the full sheet, and folds it again to where the player
  is then. No other zoom levels; left mouse held reads either close on foot. Running carries it folded.
  R puts the map away and takes out the other format, since a sheet does not grow in an instant
  (2026-11-27).
- **In a vehicle, the folded format only** (2026-11-26), in the right hand while the left stays on the
  wheel, so the view looks down to read it; R puts it away and takes it out folded again to where the
  player is, as on foot (2026-11-27). Left mouse keeps what
  the game does with it in a vehicle. The same in every car seat. A boat plays its own stock map banks (2026-11-29), the fishing
  boat's `vehicles\boat\fishingboat\*vehicule*` and the swamp boat's `vehicles\boat\swampboat\mixge_fulb_*map*`,
  untouched: only what the hand holds changes. Their thumb and index pinch the game's map about 6 cm off the
  plane the plugin stacks the sheet in, so the plugin shifts the sheet into the pinch, its edge 2 cm past it,
  measured in each boat's idle: the fishing boat holds it in the right hand at its right edge, the swamp boat in
  the left at its left. R puts the map away with the boat's own put-away and takes the compass out with its own
  take-out, in the hand that held the map, as R on foot changes the format; the swamp boat's left hand holds it
  as the right does on foot, mirrored. A car's swap by the plugin, the hand down out of view and up, was tried in
  the boats and dropped (2026-12-01): the swamp boat's sheet went toward the eye instead of down with the hand,
  and the fishing boat's hand hit the wheel; user: "use the equip/unequip anim of the map for the cycling to the
  compass and back. those anims work right". Held up over the knee so the
  view looked down as far as a car lets it takes in the whole sheet (2026-11-27); resting on the thigh,
  two thirds of it lay below the screen.
- **Paper, not a board** (2026-11-27): the full sheet is worn along its folds, not its edges, rubbed,
  creased and wrinkled the most where they cross, painted into its picture rather than shaped, and its
  top-right corner curls back under its own weight, a dog-ear when folded. Folded, it shows loose folds
  looping round at its top and bottom, so it reads as a folded map, not papers stacked, and the sheets
  behind the one read stick out here and there, the same each time.
- **No GPS**: none in vehicles, and in the hand a compass in its place.
- **A compass in its place** (2026-11-27): the multiplayer compass, `compassmulti.xbg`, its needle holding
  north. On foot with the folded map, the game's own map hold: the map in the left hand, the compass in the
  right on the GPS's motion; running with the full sheet, the compass in the right hand too; held open in
  both hands, none. In a vehicle R swaps the right hand between the folded map and the compass, held up over
  the knee, dial to the eye; the map always comes out first.
- **A diamond receiver in place of the GPS's diamond light** (2026-11-29, the user's picks): the cases
  carry a beeper, so the player carries the receiver tuned to it, on the belt, heard and never seen. It
  beeps for the nearest case still to open within 50 m, the GPS's reach, faster evenly as the case nears,
  where the GPS's light was at its fastest from 22 m; distance only, no facing. Its beep is the phone's
  message alert, unchanged. Marks on the map were the other way, but they want searching fallen soldiers
  first. It beeps 20 a minute at 50 m and 130 a minute at the case (2026-11-29, the user's re-timing of once
  a second to five a second). It beeps only while the map, the compass or the monocular is out, on foot or
  in a vehicle, as the GPS's light showed only with the map out (2026-11-29, the user's word, over beeping
  through phone calls and scripted scenes).
- **Objectives are a red sharpie circle** around the mission's location.
- **The sheet in the hand is fold panels**, flat planes with slight bumps and creases at the bent
  edges, like a map opened and folded a million times, and it has a realistic idle animation.

## What the engine gives us

- **The map is a gadget held in both hands.** `gadgets.Equipped.Map` has `bUseBothHands`, hand
  animation set 9 and the map strategy ([inventory](inventory.md#what-the-engine-gives-us)).
- **The sheet is 25.5 cm square**, its corners four bones of the gadget's own skeleton:
  `UpperLeftCorner` at (−0.109, 0.130, 0.065) and `LowerRightCorner` at (0.146, −0.125, 0.065), named
  in the gadget's `sMapCorner*Bone` fields. The markers are placed between them **(seen in data)**.
- **The GPS is a gadget of its own.** The map names the one in the hand, `archCompassArchetype`
  (`gadgets.Equipped.CompassSingle`). The one in vehicles is named by the player, in his pawn's
  `Inventory` as `archGPSVehicleArchetype` (`gadgets.Equipped.Compass_Vehicle`), on the base player
  and each of the 13 characters; the patrols' pawns leave it empty **(seen in data)**.
- **The multiplayer compass**, `gadgets.Equipped.CompassMulti`, is only in the full entity library, not
  the single-player one the game loads: `compassmulti.xbg`, a frame, the needle `DirectionMarker` and six
  marks. Its strategy, `CGadgetUseCompassMultiStrategy`, marks bases, a VIP and flag stations, none of which
  single player has, hides the marks it has nothing for, and turns the needle against the player's yaw
  **(RE-verified on the server)**. The GPS's own `CFCXCompassObjectives` turns its `DirectionMarker` to the
  objectives, puts their icons on its screen within 400 m and flashes near diamonds within 50 m (seen in
  data). Its base, `CCompassObjectives`, is the screen too: while the compass has a user and shows, `UpdateMap`
  draws the area map's sectors as scene primitives on a square `fHeightOffset` above the needle bone, its
  colour `vColor`, its size what `Finalize` measures between the `LowerLeftBone`, `LowerRightBone` and
  `UpperLeftBone` named in its `Map` block, and 2 cm a side when the model lacks any of them
  **(RE-verified on the server)**. The map's banks hang their `compass` participant on the right hand and
  `map` on the left; the vehicle banks have no `compass` participant (seen in data). `EquipGadgetItem` is
  `CEquipmentBase::Equip`, `SetIsVisible(true)` and the hand's near plane; `OnEquip` and `OnUnequip` call it
  and its twin outside a vehicle only **(RE-verified on the server)**.
- **Binding keeps the world place.** `CEntity::Bind` with its last argument 0 goes to
  `CBindingComponent::Bind`, which sets the child's frame to its place in the world relative to the bone, so
  it hangs where it already was; with 1 it keeps the child's frame as it is. On Windows it does nothing to a
  child bound already. Once bound, `CEntity::SetMatrix` (`0x104DF440` on Steam) takes the frame on the bone.
  A gadget's `CGadget::OnEquip` makes it an animation attachment of the wielder, and a bank's attach-part
  event hangs it as the plugin does: `CEntity::Unbind` (`0x104E01D0`, on the parent, with the child's id) if
  it is bound elsewhere, `Bind` to the participant's bone, place and turn zeroed
  **(RE-verified on the server and Steam)**.
- **The GPS in the hand is saved with the game.** Emptying `archCompassArchetype` left it in the
  hand, because the map strategy saves its `CompassEntity` (Inventory Overhaul's test, 2026-10-27).
  Emptying the player's `archGPSVehicleArchetype` left the GPS on a Datsun's dashboard too, in a game
  loaded from a save made before (seen in game, 2026-11-07); a new game was not tried.
- **How the GPS reaches the hand and the dashboard.** The map's `OnEquip` puts its saved
  `CompassEntity` (`+0x108` on Windows, `+0xB4` on the server) in the hand with `EquipGadgetItem`,
  outside a vehicle only, and `OnUnequip` takes it back with `UnequipGadgetItem`; the monocular uses
  the same pair. The vehicle GPS is a handle in the player's inventory view (`+0x54` of its
  implementation on Windows), which `CVehicle::SVehicleImpl::AttachToSeat` binds to the vehicle's GPS
  bone and shows with `CEntity::SetIsVisible(true)`; `ReturnGPS` binds it back to the pawn and hides it
  **(RE-verified on Steam and GOG)**. Map Overhaul's plugin skips the pair for the compass and hides the
  vehicle GPS after `AttachToSeat`: neither shows, in a game loaded from a save made with both (seen in
  game, 2026-11-07).
- **The game draws its own icons over the sheet**: safe houses, locked guard posts, arms dealers,
  bus stops, masts, Mike's bar and the objective, on the area map, the town plan and the back (seen in
  game, 2026-11-07); see how it places them below.
- **The player's arrow is a marker the map names**, `archPlayerMarker`
  (`gadgets.ObjectiveIcons.PlayerPosition`) **(seen in data)**.
- **The gadget carries tables of marker kinds**: `MarkerTypes`, which kinds blink as they appear
  (`Objective` only), and `MarkerVisibility`, which kinds show on each side of the map, `World`, `Area`
  and `KeyLocation` (the town plan) **(seen in data)**. The mission targets are all kind `Objective`:
  the mission's own, the Underground's, the subvert offer, the buddies' missions and their targets, and
  the world exit; the mission givers are other kinds (`HQ`, `CellTower`, `WeaponShop`, `Underground`,
  `MikesPlace`, and `City` for the faction towns' hub) **(seen in data)**. A giver's archetype names two
  icons, `archMapEnabled` and `archMapAvailable` (the `_MissionAvailable` one), and the map draws the second
  while the mission scripts have set the giver Available **(RE-verified on Steam)**.
- **The opening mission's map tutorial gates the story.** `a1bu00_storymission` has the player open the map
  (tutorial 1, `TutorialMapSelected`), then shows TU09, "Press `{flipside}` to change the scale of your map",
  and waits on tutorial 16, `TutorialToggleAreaMap`, then on 21, `TutorialCloseMap`; only after them does it
  set `Tutmapdone` and, 9 s on, start the lieutenant's phone call that carries the story (seen in data). A
  script's tutorial number is the challenge `GetTutorialType` names; `TutorialToggleAreaMap` completes on the
  entity event `toggle_areamap`, which only `CGadgetMapStrategy::SetMapType` sends, as the map turns to its
  area map (type 1; `toggle_detailmap` for 2), `TutorialCloseMap` on `close_map` from the map strategy's
  `OnUnequip`, `TutorialBinocularTargeting` (18) on `equip_monocular`, `TutorialPhonecall` (19) on
  `call_picked` from `CGadgetUsePhoneStrategy::PickCall` **(RE-verified on the server)**. Windows'
  `SetMapType` is `0x106F0610`, the map type at `+0x138` **(RE-verified on Steam)**. Tutorial 17, the detail
  map, is not used by any script (seen in data).
- **The phone is a gadget of its own**, `gadgets.Equipped.Phone`: the cell detonator's model, arm set 33 and
  the phone strategy, answered with the map key (seen in data).
- **How the map places its icons** **(RE-verified on Steam)**. Every frame the map is out,
  `UpdateMarkers` hands each marker the marker manager lists to `ProcessMarker` (Steam `0x106F1640`).
  If its kind shows on this side of the map, `WorldSpaceToGadgetMapSpace` (`0x106ED0B0`) turns its
  position into a spot on that side's picture, 0 to 1 across the cell's area map, the town plan or the
  world map, and lays it on the rectangle the corner bones span, flat; a marker off the picture is
  clamped to its edge and drawn as its arrow, turned toward it. The icon is an entity from a pool,
  hung with `CEntity::Bind` on the bone the strategy's `+0xC0` names, the lower-left corner, and moved
  there every frame with `SetPos` and `SetAngles(0, 0, angle)`, both in the frame of the bone it hangs on. The markers' records are at the strategy's `+0x14C`, `0x1C` bytes each: the
  marker's handle, then at `+8` and `+0xC` its icon's and a second icon's.
- **While the map is out**, input set `mapcompass`: releasing left mouse sends `toggleicons`, right
  mouse sends `draw_monocular` and `holster_monocular`, and R sends `flipside`
  (`common\config\inputactionmapcommon.xml`). Left mouse's press still sends `startshooting`, which
  Inventory Overhaul's notebook uses (seen in game); its release seems not to send `stopshooting`, since
  a reading that ended only on it stayed zoomed in the user's play (inferred).
- **The monocular hides the map.** `DrawMonocular` (Steam `0x106EFB40`, GOG `0x106E2420`) puts the
  monocular in the hand, hides the map and its GPS, and sets the strategy's `MonocularEquipped` (`+0x2D9`
  on Windows, `+0x1B9` on the server); `HolsterMonocular` shows them again and clears it
  **(RE-verified on Steam and GOG)**.
- **The map strategy's `Update` runs every frame** whether the map is out or not; its equipment's
  wielder is the player while the map is out and through the holster, and no one from just after
  `OnUnequip` (seen in game, 2026-11-07, by a probe in Map Overhaul's plugin).
- **The diamond cases the GPS finds are a list.** `CDiamondsManager::ms_instance`, an entity's handle, keeps
  each case's place and entity id: `RegisterDiamond` adds it as a `CPickupDiamond` activates, and as a
  `CPickupMissionItem` with `bAddToDiamondIndicator` does (`CarverTape`, in both worlds' libraries);
  `UnregisterDiamond` takes it out as it deactivates or shuts down, as it is opened (`GivePickup`) and as a
  save that has it opened loads (`PostStateLoad`). So it holds the cases still to open in the sectors loaded.
  The GPS's `CFCXCompassObjectives::UpdateDiamondLocator` takes the nearest within `fDistanceRange` whose
  entity has no `CPickupDiamond` or one that `IsPickable` (not opened, and `bPickable`); its light flashes
  every `max(fFlashRateMin, (d / range)² × fFlashRate)` seconds, 1 s at 50 m and 0.2 s from 22 m in, and
  stays lit within `fAngleRange`, 5°, of facing the case **(RE-verified on the server)**. On Windows the list
  is at `+0xE0`, its count at `+0xE4` of the manager's entity, 0x18 bytes a case, the id at `+0x10`;
  `IsPickable` is the pickup's vtable slot `0xA0`; Steam's `UpdateDiamondLocator` is `0x106C2660`
  **(RE-verified on Steam)**. Each case also beeps itself within its `fBeepRange`, 5 m, once a second (seen
  in data).
- **What the sheet can show** is three sets of textures: the world map, an area map for each level
  cell at 1 m a pixel, and detail maps of named places ([the map textures](../engine-internals/world-loading.md#the-map-textures)).

## Built

- **The sheet held open** (2026-11-07): 1:4 500, 84 cm, 50 cm from the eye with its side columns
  bowed 30°, filling a 4:3 view at the install's 87° with the hands on its edges on 16:9; the map's
  banks remade by `hold.py` (seen in game). After the user's first play it is held 40° below the level
  view, its top edge about on the horizon and the sheet reaching down toward the legs, so the view
  looks down to read it (seen in game, by script). Then, at the user's word, further out on all but
  straight arms, 62.5 cm, and printed at 1:3 600 so the 1.06 m sheet fills the same view (seen in the
  Blender preview; not yet seen in game).
- **Level while the view looks up and down** (2026-11-07): the plugin turns the upper body back about
  the eye by the view's pitch while the map is out ([the look](../engine-internals/first-person-aiming.md#the-bodys-skeleton)),
  eased in and out over a quarter second (seen in game, by script, at 73° down and 78° up). It eases out
  while the monocular is up, which turned the monocular off the eye by the view's pitch (seen in game, by
  script, against the retail map).
- **Folded and open** (2026-11-26): the map comes out folded, the nine panels stacked into the square of
  the one the player is in, 45 cm from the eye, held at its edges in both hands; R opens the sheet and
  folds it again. The folded hold is an arm set of its own, MOVE's 9 cloned onto 45, which the plugin
  gives the arms as the strategy gives them the monocular's (seen in game, by script: out, read close, R
  both ways, the monocular and back). R sends the pawn's state machine the signals the map key's toggle
  does in a vehicle, `holsterweapon_now`, which plays the game's 0.37 s put-away, and once the map has no
  wielder calls the map key's own toggle, which takes it out in the other format (seen in game, by
  script, both ways and in a Datsun, 2026-11-27). `drawweapon_now` took it out on foot but not in a
  vehicle, where the toggle selects the map and sends `switch_equip`. From the full sheet to the folded
  one, the left hand rose and dropped onto the folded map, which looked wrong to the user: the game's
  put-away lifts the map's edge and its take-out rises past where it is held. The full sheet is now put
  away down and in, and the folded one eased up to its place; R cycling then looked right to the user.
  Taken out with the map key, the left hand still started high: the game gave the arms the map's own set
  9 and the plugin 45 only once the map was out, so the open take-out's first frames played. The set
  `CInventoryViewPawn::UpdateEquipAnim` gives is the map gadget's `iAnimationValue` **(RE-verified on the
  server)**; 45 in the map's data changed nothing in the user's game, a save seemingly keeping the field,
  so the plugin writes it each frame, the set of the format the map will come out in (not yet seen in
  game). Where the game carries the map lowered it is folded the same way in
  either format, the right arm's swing 12.8 cm clear of it (measured in Blender); an earlier running fold,
  the left column over the middle and the top row back, had the user's "good, it makes it more compact".
- **Over the knee in a vehicle** (2026-11-26): the folded sheet in the right hand, its right edge held,
  stays put as the view turns (seen in game, by script, in a Datsun's driver's seat). The game seats the
  body with its own animation and hangs the map from the view's bone, so the plugin sets the sheet from the
  posed thigh and bends the right arm onto it each frame. A car's view tips only about 30° down: resting on
  the thigh, the sheet showed only its top third, so it is held 28 cm above the thigh's line over the knee,
  tipped 50° toward the eye, and looked down that far the view takes it all in (seen in game, by script,
  2026-11-27). It is drawn in 5 cm toward the chest, 7 cm left and 13 cm higher still (2026-12-01), the user's
  numbers, so a wheel close in front, the jeep's, leaves room, the buggy's bars stay clear of it, user: "move the
  map around 7cm left that way it doesnt collide with bars in the buggy", and the sheet's bottom edge stays in
  view; 6 cm higher
  was not enough, user: "the map needs to be higher by ~7cm", and 10 cm in was too far, user: "the map can be
  closer to the wheel by about 5cm". Hung instead from the game's own right hand on the banks' grip, the arm
  left as the game poses it, with R as in a boat, it was tried and taken back (2026-12-01), user: "what you did
  is way worse than what we have before. revert it". Each car seats the body its own way, so one place set from
  the thigh lay differently against each car's wheel: buried at the belt on the quad, in the buggy's bars, far
  from the Rover's wheel. The sheet is held from the steering wheel instead (2026-12-01), the user's pick:
  "the steering wheel is what needs to limit the position of the map/compass": 14 cm behind its middle toward
  the chest, 7 cm right of it and 8 cm above, where it lay in the Jeep Liberty, user: "the jeep liberty is good
  now". Every car model has the bone, `SteeringWheel`, but the mission Rover's, which keeps the place set from
  the thigh; user: "all cars work perfectly now". The DLC's quad is not held as a car: it has map banks of its
  own, `vehicles\dlc\quad\*quad*eqmpcp`, the map in the right hand, the left on the handlebars, so it goes as the
  fishing boat does, the sheet in that hand's pinch, R through its own put-away and take-out with the compass in
  its place (seen in game, by script); held as a car it had no sheet and no swap, user: "the persisting missing
  map and compass anim for the atv". The plugin knows it by `MudGuard_Back_State`, a bone no other model has.
  On the quad R swaps them as in a car, the plugin taking the right hand down out of view beside the tank,
  the sheet with it, and up again with the other (seen in game, by script, pictures back to back): its own
  put-away ends with the hand back on the handlebar, and only then does the game count the map away, so a
  take-out at once played twice, user: "it equips the compass momentarily and then it pulls back and equips
  for real a second time", and one after the hand settled showed the grab, user: "we only want to unequip
  and then the equip, no handlebar grabbing inbetween"; the user's pick of the car's swap there.
  The fishing boat's wheel had the same grab, user: "the large boat does the reach to the wheel during a R
  cycling", and swaps the same way, the right hand taken 42 cm back toward the body, 21 cm down and 11 cm
  right, where its own put-away takes it, behind the eye and clear of the wheel 25 cm under the held map, its
  sheet hanging from the view as the quad's does (measured on the user's drive). The swamp boat keeps its own
  put-away and take-out. Put away, the right hand was left reaching for it; it now goes back to the wheel (seen in
  game, by script). At the user's word (2026-11-27) the sheet is no longer a card sliding in: it swings up
  in 0.4 s from beside the thigh, standing on its edge in the hand, turning with the hand toward the eye,
  and held it drifts as a hand does and gives with the car's jolts. The vehicle banks keep only the
  fingers' grip, so the arm is the game's wherever the plugin has not bent it. The sheet flashed at its
  held place as the map came out: the take-out blends in from rest, where the stowed share read 0, held,
  and the first frame comes before the plugin's update sees the player seated. The banks now key how far
  out the sheet is, 0 stowed, and mark themselves a vehicle's, so the plugin seats the sheet from their
  first frame. Leaving the bank's sheet 20 m below the eye instead hid the map whole, culled with its
  root, the hand holding nothing (seen by the user). The user: "the whole car part is now good and
  verified and works, both the flash is gone and the movement and the visibility is fixed".
- **Left mouse held reads the sheet close** (2026-11-07): the view zooms three times closer over 0.3 s,
  the look slowed with it, and the upper body is turned back by however far the look turns, so the
  mouse moves the view across a still sheet; 0.6 rad off its middle the sheet comes along. Let go, it
  zooms out and the sheet swings back in front. The icon toggle on left mouse is gone (seen in game, by
  script: right, left and down over the sheet, let go, and the map put away while zoomed). The
  monocular raised with left mouse held is not tried. In the user's play the zoom stayed in once let
  go: the map's input set answers left mouse let go with `toggleicons`, not `stopshooting`, which now
  ends the reading too (seen in game, by script, letting go with `toggleicons` alone).
- **Only the mission targets' icons, fixed on the paper** (2026-11-07, the user's picks): the game's
  own icons for now, the user making new ones later. Each sits at its true place on the whole sheet,
  hung on the fold panel it lies on, so it keeps its spot as the columns bow and flex and as the sheet
  is read close (seen in game, by script, with safe houses, arms dealers and bus stops shown for the
  check, each on its note, the bowed columns' too).
- **The mission givers' icons back** (2026-12-17, the user's pick, from a player's report that no mission
  could be found): every giver shown as the game shows it, its `_MissionAvailable` icon while a mission
  waits; the guard posts, safe houses and bus stops stay off, the notes marking them.
- **The givers only while a job waits, with the game's own icons** (2026-12-17, the user's word): a giver's
  plain icon goes and its `_MissionAvailable` one stays, the headquarters shown on the sheet too, which the
  game keeps to its town plans; world 1's exit is not marked, one road leading to Bowa-Seko. Marks drawn in
  marker in place of the game's icons were built and dropped the same day - sharpie pictograms with an
  arrow to the place, then a thick X and a word in the notes' handwriting: at the sheet's size the words
  read either too small or crowding the print (user: "scrap the whole thing. it doesnt work").
- **Sharp at the folds** (2026-11-26, at the user's word): the panels are flat and meet at a crease;
  the 4 cm rounding of the folds between the columns, built 2026-11-07, is gone. The paper's picture is
  2048 px, half what it was, since at 4096 it looked finer than the game around it (not yet seen in
  game).
- **The compass** (2026-11-27): the GPS, which a save keeps, given the multiplayer compass's model and
  skeleton, its part name kept so the map's banks hang it on the right hand, its objectives silenced; the
  folded set on the game's own map motion; the plugin seats it in the palm where the GPS's screen was,
  turns its needle to north by the player's heading, and in a vehicle puts it in the hand and binds it there
  itself. The user: "everything looks good except": the folded map then brought 5 cm nearer the eye, the
  compass 5 cm lower in the hand, and both held 35° lower while the folded map is up to read, since the game
  holds its map at the eye's height and the level hold kept it there. The user: "it all looks better now",
  but for four things. A white square on the dial, which the user knew for the GPS's map screen: its corner
  bones are all set on the compass's root, so it has no size (below). The left hand 4 cm in from the folded
  sheet's edge, its fingers through the paper: the sheet is 35 cm wide against the game's map's 27, so the
  folded banks move the hand out along the map to the edge, keeping its turn. The paper too bright, the
  eye's adjustment to light swinging with it: toned to 0.35. The glass a milky glare over the dial: it is
  the watch's glass, so the compass has a copy of its own at half the colour, shine and reflection. The
  multiplayer marks' parts are shrunk to a point in the layer's model, in place of the plugin hiding their
  bones. Then the compass 1 cm lower still, at the user's word; the user: "all works perfectly" but the
  compass in a vehicle, where the right hand held nothing. No vehicle bank has a clip for it, so the plugin
  poses it itself, and sets it on the hand after binding it; that alone did not show it (seen by the user,
  the log saying it was taken and posed). The plugin now lets go of whatever holds it before binding it, as
  the game's attach-part event does, and logs where it is a second later. Then it showed the first time R
  took it out and not after being put away and taken out again, the log the same both times: bound, shown,
  at the hand. Putting it away re-poses its bones at rest, `ObliterateAnimTree`, so its skeleton's box, which
  posing makes round the bones' places, shrinks to the root at the wrist, 9 cm from the dial; the plugin
  makes the box again round where it puts the bones. That changed nothing for the user; the log showed the
  graphic component's own copy of the compass's frame at the hand too, and in that run the map first came out
  in the car, so only the takes after a put-away failed. `UnequipGadgetItem` ends in `CGadget::OnUnequip`,
  which takes the compass off the wielder's animation and `ObliterateAnimTree`s it, and in a vehicle no bank
  sets it up again. The plugin now writes the bones' frames in their parents' too and marks the skeleton to
  be posed each frame while the compass is in the hand. The same run crashed on quitting with the compass out:
  the put-away handed `UnequipGadgetItem` the pawn kept from the take, gone by then; it now takes the map's
  owner as it is that frame, and none while the game unloads. The user: "now it works perfectly", but each
  take-out after a put-away started later than the one before. The plugin now equips it once in a vehicle and
  R only shows and hides it; it goes back to the game once the map is away out of the vehicle. Still R waited:
  the pawn's state machine lets `holsterweapon_now` pass only once the take-out has played out, and the
  plugin gave up on it after 3 s. In a vehicle R now swaps what the right hand holds by the plugin alone, down
  to the thigh and up again in 0.3 s each way, the map staying out for the game (not yet seen in game).
- **The card swings** (2026-11-27, the user's pick): it follows the player's heading on one damped spring,
  a swing about a tenth past it as the player turns, settled in about a second, as a liquid-damped lensatic
  compass's does; the hand's sway and the car's jolts do not move it, the user wanting it as simple as a
  2008 console game would make it. The user: it still turned as fast as the player; slowed to round to north
  1.2 s after a turn, a sixth past it, settled in under 3 s (not yet seen in game).
- **No icons on the compass** (2026-11-27, the user's word: "get rid of all of those overlay icons"): a yellow
  arrow stood at the hand in a vehicle. The GPS's `CCompassObjectives::ProcessMarker` spawns, for each map
  marker whose `CMapElementComponent` names an `archCompass` icon, that icon, an `archCompassDir` arrow and an
  `archBlinkCompass` blink, bound to the compass's lower-left corner bone, the arrow shown toward the objective
  when it lies out of the screen's range, as all did with the range 0; `CGadgetUseCompassSingleStrategy::OnEquip`
  starts it by `SetUser` **(RE-verified on the server)**. The objectives naming them, `MissionObjective`
  (`MissionArrowGPS`, the yellow arrow), `GRINObjective`, `MissionSubvertAnte`, `PartnerMissionObjective`,
  `WorldExit` and in world 2 `UnLockedSafeHouse`, have them emptied (not yet seen in game).
- **The diamond receiver** (2026-11-29): once a frame, at the end of `CXGame::Update`, the plugin walks the
  manager's list as the GPS does and beeps for the nearest case that counts within 50 m, `60 / (130 − 2.2d)`
  seconds apart. Its time is the game clock's, which stands still while the game is paused. The beep is the
  phone's message alert, the audio record copied unchanged into the layer's own bank, `00f80002.spk`, played
  through the player's foley as Flashlight's click is. It installed and beeped on GOG, a case 13 m away (seen
  in `fcse.log`); the user then re-timed it to 20 a minute at 50 m and 130 at the case, and had the case's
  own beep go: `fBeepRange` 0 on every case, since `CPickupDiamond::Update` beeps while the player's squared
  distance is no more than the range's **(RE-verified on the server)**. It listens only while the plugin's
  folding has the map out: the map's equipment wielded, the compass and the monocular with it, since the
  monocular comes up only from the map's action map (`common_mapcompass`); not yet heard in game.
- **Lit as the world is** (2026-11-07): the paper no longer uses the map's lighting, which gave it half
  the sky's light whichever way it faced and never let it shade below a fifth of the sun; it takes the
  world's light as the hands do, its colour toned to 0.5 (seen in game, by script, under trees and in
  Pala's sun). The user found it too bright, the eye's adjustment to light swinging with it (2026-11-27):
  toned to 0.35 (not yet seen in game).

## Open

- **The panels' size.** The drawn sheet is 5.12 km with its margin and the area inside the neat line
  3.2 km, so 3×3 panels are about 1.7 km each over the whole sheet, or a little over 1 km each with
  the margin trimmed.
- **What the map strategy shows on the sheet**: one level cell's area map or a window that follows
  the player, how it zooms, and what the flip side shows.
- **Whether a sheet of several panels can show several area maps**, and whether bigger textures load.
- **Whether a gadget can be out while driving**, and how the lap sheet is placed.
- **The idle animation**: the map's clips in hand animation set 9.
- **The red circle**: the objective's icon is the map's `Objective` marker, an archetype the marker
  names (`gadgets.ObjectiveIcons.MissionObjective`); the user's own icons are to replace the game's.
