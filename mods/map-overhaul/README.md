# Map Overhaul

A realistic map in place of the game's drawn one, and a compass in place of the GPS: each world as a military
topographic sheet, the kind handed over at a briefing, drawn from the world's own data. The idea is
issue #29, the design `docs/docs/design/map.md`. So far on foot the map comes out folded down to the fold panel the
player is in, in the left hand on the game's own map hold with the compass in the right, and R puts it away and
takes out the whole sheet, held in both hands, or the folded one again; the map has lost the player's arrow, the
GPS in the hand is the multiplayer compass, its needle holding north, and the plugin keeps the GPS off the
dashboard (seen in game, 2026-11-07, from a save made with both). The sheet stays level as the view looks up and
down past it, and left mouse held reads it close in either format; it creases at its folds, takes the world's
light, and shows only the game's own icons of the mission targets and of the places with a job waiting, each at
its place on the paper. In a vehicle it is folded only
and held behind the steering wheel in the right hand, read by looking down at it, and R has the right hand hold the
compass there instead. In place of the GPS's diamond light, a receiver on the belt beeps near a diamond case still
to open while the map is out, faster as it nears.

## The sheet

`extract_world.py --world world1` (or `world2`) reads that world out of an extracted `worlds.fat` (by
default `tmp\gamefiles\worlds\worlds`) into `work/<world>/`: the ground's heights and each sector's water
from the `.sdat` files, the road, river and path splines from `<world>.mapsdata.fcb`, and every placed
entity with a bounding box, a detail-map rectangle or a `mapsdata` role, from the sector files and the
entity library. It takes a few minutes and runs once per world.

`render_map.py --world <world>` draws `work/<world>-sheet.png` from that, 5120 px a side at 1 m per pixel,
the world's own extent:

| Layer | Drawn from |
|---|---|
| Height tints, 20 m bands to 100 m, then 50 m | the heights, smoothed over 1.5 m |
| Contours every 10 m, labelled every 50 m; spot heights | the same |
| Water and shorelines | ground below its sector's water level, where the sector has still or river water |
| Roads, white in a black casing; tracks | the road and path splines |
| Bridges, as road | a road stops at each riverbank; where bridge decks stand between two road ends, the ends are joined |
| Railway | the track pieces, by their boxes |
| Buildings | models under `graphics\buildings\`, 6 m² or more, by their boxes |
| Names | the detail maps' entities, in the world's `WORLDS` entry: world 1's 21 in `LEBOA_SAKO` and the summit as Mt Thabamolaetsa, world 2's 24 in `BOWA_SEKO` and its largest lake as Lake Segolo |

The neat line is the playable square the game's world map covers, a sector wider each side, the same
square in both worlds; the paper's edge is 300 m outside it, in a margin that holds the title, legend,
scale bar, layer tints and north points. The printed scale is `SCALE`, 1:3 600, which makes the paper
105.6 cm in the hand. World 1 is sheet 3 of series M712, Leboa-Sako, and world 2 sheet 4, Bowa-Seko,
the next south: world 1's bottom row of level cells is world 2's top row, so world 2's grid goes on
4096 m south of world 1's. `--region` and `--scale` draw part of the world for a closer look.

Over it, `notes.py` writes what the previous owner marked in blue ballpoint, in Nothing You Could Do (a
Google font under the SIL Open Font License, fetched into `work/fonts/` the first time) with a little
tilt; `--clean` leaves them off:

| Note | Drawn from |
|---|---|
| A sketched diamond on each guard post, and `G.P.` | the `Objectives.PGP.*` markers in `mapsdata` |
| Safe houses, a sketched house and `S.H.`; bus stops, circled | the `SafeHouse_*` and `BusStation` markers |
| Arms dealers, circled and `A.D.` | the `weaponshopbld_01` shop buildings; the one by Mike's Bar has no `WeaponShop` marker |
| The game's names for places, and what its text says of them, after the printed name | the world's `REMARKS`, from `docs/docs/lore/places.md` |
| A key in the top margin | |

A remark that would cover a printed name or another note moves a little higher or lower, or to the
other side of the name, and stays put if nothing is clear.

`paper.py` then lays the print on paper: faded a fifth of the way to a yellowed paper and a tenth
greyer, an uneven tone that only ever yellows, and a fine grain. The ink goes on last as a multiply,
skipping a little on the grain, so it reads as written on the sheet rather than printed with it.

## The layer

`build_layer.py` draws both worlds' sheets and writes `layer/`, which `jackall-cli mod build` installs:

| Part | What it is |
|---|---|
| `worlds\world*\mapcompass*.xbt` | each world map, which the bus-stop, desk, wall and rolled maps show: the sheet's playable square, 1024 to 4096 m, shrunk to 1024 px. The game's area maps and town plans stay its own, since the held map shows only its paper |
| `graphics\objects\mapcompass\sheet\` | the sheet in the hand (`sheet.py`): the paper at its printed size, centred on the map's root, open in 3×3 panels on hinge bones at the folds; the side columns rest 6° toward the eye and the rows flat. A `Format` bone with no paper carries the bank's word on how the sheet is held. Each panel is flat, 16 cells a side, so the paper creases sharply where the clips turn the side columns 30° in all; but the top-right panel's outer corner hangs back under its own weight, curled from a line across the corner 14 cm in to 4 cm behind the paper at its tip, which shows in the folded block too as a dog-ear (sheet.h's `Hang`, which also sets that panel's icons back with it). Four loops of paper on bones of their own, `BendB1`, `BendT1`, `BendB2` and `BendT2`, are the bends a folded map shows at its edges: each runs from a sheet's edge out 1 to 2.5 cm, unevenly along it, and round to the sheet 2.5 mm behind, puffed 6 to 8 mm forward, printed outside with the map going on from a fold line and plain inside. It is drawn with `world1.xbm`, a copy of the map's paper material that keeps its name MAPTOP, the material the game's map texture update puts its map on; the plugin has that update put the loaded world's paper there instead, `world1.xbt` or `world2.xbt`. `world2.xbm`, a second copy named WORLD2 that draws nothing, is carried so world 2's paper is loaded with the model. Each world's paper is its sheet at 2048 px, worn along its folds (`paper.folds`): the print rubbed toward bare paper in a 5 mm band, unevenly, twice as hard where folds cross, a broken crease line down each fold, and 30 to 45 short wrinkles across each, a third of them by the crossings, each a crease line between a shadowed band and a lit one facing the light from the top left. The copy drops the `Map` flag, under which the `Generic` shader lights a map with half the sky's light whichever way it faces and never shades it below a fifth of the sun, so the paper takes the world's light as the hands do; `PAPER`, its diffuse colour 0.35, keeps it from coming out overbright and from swinging the eye's adjustment to light as it comes and goes |
| `graphics\objects\mapcompass\compassmulti.xbg`, `compasslens.xbm` | the compass's model: its lens on `compasslens.xbm`, a copy of the glass it shares with the watch at `GLASS`, half its colour, shine and reflection, so the dial reads through it; and the six multiplayer marks' parts shrunk to a point, since single player never fills them |
| `graphics\characters\_common\animations\equipment\equipped_gadget\` | the map's 17 banks on foot, remade in place by `hold.py` for both hands with the sheet open, and again folded under their names with `eqmpcp` spelt `eqmpfold`, on the game's own motion; and its 4 banks in a vehicle, whose right hand's fingers grip the folded sheet's edge (below) |
| `graphics\move\movemgr.bin` fragments | MOVE's `EquippedWeapon` 9, the map's arm set, cloned onto 45 and pointed at the folded banks: the set the plugin gives the arms while the map is folded |
| `worlds\world*\generated\world*_depload.dat` fragments | each folded bank loaded wherever its open twin is; and the compass's model with its materials, and each material the world lacks with its textures, read off the layer's model, so it loads in single player |
| `gadgets\Equipped\CompassSingle` | the GPS in the hand, which a save keeps, given `gadgets.Equipped.CompassMulti`'s descriptor, graphic objects and skeleton, from world 1's full library, where the multiplayer compass is: `compassmulti.xbg`, a lensatic compass with a needle and six multiplayer marks, which the layer's model shrinks away. Its part name stays `compass`, so the map's banks hang it on the right hand as they hang the GPS; its strategy stays the GPS's; and its `CFCXCompassObjectives`, which a fragment cannot take out, is silenced: no objectives' icons within range 0, no diamond light within 0 m, and no map screen, whose corner bones are all set on the compass's root, so the square it draws the area map on above the needle, 2 cm a side on a model without them, has no size |
| `Domino\Objectives\*` fragments | every objective that names the GPS's icons, five in world 1 and five in world 2, has `archCompass`, `archCompassDir`, `archBlinkCompass` and their vehicle twins emptied: the GPS's `CCompassObjectives` spawns an icon of each objective on the compass, and an arrow toward it when out of its screen's range, which with the screen gone was every one, a yellow arrow at the hand |
| `gadgets\Equipped\Map` | the map pointed at the sheet, the same in both worlds: its descriptor, a graphic object per panel and bend and its skeleton, the four corner bones kept at the sheet's corners for the game's icons |
| `player\MainCharacter\PawnPlayer*` fragments | `archGPSVehicleArchetype` emptied on the player and each character; a saved game's Datsun still showed its GPS |
| `gadgets\Equipped\Map` fragments | also `archPlayerMarker` emptied: no arrow for the player on the map; the three `MarkerVisibility` tables turn off `PGP`, `SafeHouse`, `BusStation` and `Other`, which the print and the notes show, keep the mission targets and givers as the game has them and turn `HQ` on, which the game keeps to its town plans; and the town plans' icons of what lies about and the diamonds' emptied |
| `Domino\Objectives\*` givers | `archMapEnabled` emptied on the seven givers (`APR_HQ`, `UFLL_HQ`, `HUB`, `CellTower`, `WeaponShop`, `GRINLocation`, `MikesPlace`), so the map draws one only in its Available state, its `archMapAvailable`; and on world 1's `WorldExit`, which it never draws |
| `OA_MissionPickups\MissionPickups\DiamondBriefcase_*` fragments | each diamond case's own beep silenced, `fBeepRange` 5 to 0, in both worlds: the receiver beeps for it |
| `soundbinary\00f80002.spk` | the diamond receiver's beep: the phone's message alert (`00455cff.spk`), its audio, sample and event given this mod's ids `0x00F80000` to `0x00F80002`, the audio unchanged |
| `languages\*\oasisstrings.fragment.xml` | copied from `strings\`: the opening mission's objective and the two tutorial hints that sent the player to the GPS's diamond light (`A1BU00_07_ABM_01`, `A1BU00_07_UBM_01`, `TU30_MESSAGE`, `TU43_MESSAGE`) tell of the receiver, in all 11 languages |

Each world map keeps the game file's header and its levels, a `_mip0` the top level alone and the other
the rest of the chain, compressed to DXT1 by `tools\third-party\FCBConverter\texconv.exe`. The layer
`build_layer.py` writes is committed whole, so a release zips it as it is; what it is drawn from stays
in `work/`, made again from the game's archives by `extract_world.py`. `python tools\fc2drive\scenarios\map.py`
takes pictures of the map in the hand on a hill, in Pala and from a Datsun's seat.

### The hold

`hold.py` (Blender, through BlenderFC2) remakes each bank the map has on foot. The sheet's middle is
62.5 cm from the eye and 40° below the level view, facing it, its side columns bowed 30° toward the eye:
its top edge lies about on the horizon and the sheet reaches from there down toward the legs, so the
hills show above it and the view looks down to read it, the plugin keeping it there. The distance holds
the sheet out on all but straight arms, the hands 96% of the arm from the shoulder in the idle, and the
sheet's size is scaled with it, so looked at, at the 87° field of view this install plays at, its edges
lie just past a 4:3 screen's and the hands show on them on 16:9. The game's field of view is a 4:3
screen's width and a wider screen sees further to the sides (UFCP's `WidescreenScale`), measured against
an earlier in-game picture to within 10 px. A 75° view would leave the hands off a 16:9 screen.

The left hand holds the left column's edge 3 cm below the middle, as the idle's held the map's edge, and
the right one the right edge, mirrored. The sheet keeps half of each bank's sway of the map against the
idle, all of it in the draw and holster; where a hand would be over 97% of the arm's 52.2 cm from its
shoulder the sheet comes toward the body (5.5 cm walking, 13 cm in the draw, 2–3 cm in the jumps). Put
away open, the sheet slides down and in to below where the game's map ends, without turning, since the
game's turn lifted the left hand 27 cm; taken out folded, it is eased from where the game's map starts to
where it is held, since the game's rose 18 cm past it and dropped onto it. The
columns flex 1.2° either way to the bank's rhythm, each to its own beat, and the middle column is
written at its rest too, since the game misplaces a bone left out under bones it writes (`mab.md`'s
writer rules).

Folded (`hold.py ... folded`), the banks are the game's own: each one's map clip is only written again for the
sheet's skeleton, its root where the game holds the map in the left hand but 5 cm nearer the eye, so the hand is
behind it but the thumb, which the plugin stacks the panels on. The folded sheet is 35 cm wide against the game's
map's 27, so the left hand is moved 4.1 cm out along it to its edge, keeping its turn, reached by the elbow and
shoulder and, where the map is carried lowered, the collarbone too; the right arm and the compass in it keep the
game's motion. The game holds its map at the eye's height; the plugin's level hold turns the upper
body 35° lower while the folded map is up to read. Running and sliding with the sheet open,
where the game carries the map lowered, the folded sheet hangs from the left hand where the bank has it, the
right arm's skin 12.8 cm clear of it at the closest, the compass in that hand. Every bank keys `Format`'s x: 0
held, 1 lowered.

In a vehicle the game seats the body with an animation of its own, and the banks' legs stand, so the
plugin sets the sheet over the knee and the hand on it (below). The four vehicle banks only grip: the right
hand holds the folded sheet's right edge as the left holds the left one on foot, mirrored, which gives its
fingers, the arms staying the game's, and `hold.py` prints that grip for the plugin's `kGrip`. `Format`'s y
keys how far the sheet is out of its stowed place beside the thigh, easing from 0 to 1 over 0.4 s as it is
taken out and back as it is put away, so a bank only blending in from rest still has it stowed; and its z is
1, which seats the sheet from a bank's first frame, before the plugin's update has seen the player seated.
The game's map banks are replaced at their own paths, so the map keeps its
MOVE index 9; Inventory Overhaul's notebook is built from the map's banks in the install, so build it
without this layer.

`build_layer.py` gives `hold.py` the game's own banks, the map and the protagonist's body, copied out of
the extracted worlds archive into a small tree first. The install will not do once this layer is
deployed, since its patch then holds the banks already remade, and remaking those again throws the hands
off the sheet; nor will the whole archive, since a loose `fc2model export` from it takes an animal's
`pelvis_ref.skeleton` for the human one and poses the wrong body.

`preview_hold.py` draws the held sheet as the game's camera sees it at 87° on 16:9, with the 4:3
screen's edges in yellow, for checking a change without the game, from the pack and picture
`build_layer.py` leaves in `work/`, `held.fc2model` open and `folded.fc2model` folded; the view looks
level, or down by the degrees given; `--folded` stacks the panels as the plugin does:

```
blender -b --python preview_hold.py -- work\held.fc2model work\world1-paper.png _idle_ 0 preview.png 40
blender -b --python preview_hold.py -- work\folded.fc2model work\world1-paper.png _idle_ 0 preview.png 40 --folded
```

## The plugin

`MapOverhaul.dll`, an FCSE plugin (`src/`), does what the layer's data cannot:

| Part | How |
|---|---|
| The compass in the right hand (`compass.cpp`) | on foot the game puts the map's own `CompassEntity` (`+0x108`), the re-skinned GPS, in the hand with `EquipGadgetItem` as the map comes out, and the map's banks hang it on the right hand. Each time its skeleton is posed, `CompassFrame` and `DirectionMarker` are set from its root where Blender seats them, the needle 6 cm down from the GPS's arrow along its length, the thumb on the lid, and the dial facing where the GPS's screen did, the needle turned about the dial's axis by the card's heading from north, so it holds north: the card swings slowly after the player's heading on a damped spring, 2 radians a second at a damping of 0.5, round to north 1.2 s after a turn, a sixth past it and settled in under 3 s, and comes out settled; both at a ten-thousandth of their size while the full sheet is held open. In a vehicle, where the game leaves it in the pocket, the plugin equips it with `EquipGadgetItem` the first time R asks for it, lets go of the pocket with `CEntity::Unbind`, binds it to the pawn's `R Hand` with `CEntity::Bind` and sets it on the hand with `CEntity::SetMatrix`, since the bind keeps its place in the pocket as its offset; after that R only shows and hides it with `CEntity::SetIsVisible`, since each of the game's put-aways and take-outs left the next take-out a little slower, and `UnequipGadgetItem` gives it back once the map is away out of the vehicle. No vehicle bank animates it, so the plugin poses it each frame, writing its bones' frames in their parents' too and marking it to be posed, its root where the map's idle has the GPS's in the hand, and makes its skeleton's box again round them; the right hand reaches the held place with the needle where the plugin seats it |
| No GPS on the dashboard (`gps.cpp`) | after `CVehicle::SVehicleImpl::AttachToSeat` binds the player's vehicle GPS to the dashboard and shows it, `CEntity::SetIsVisible(false)` hides it again |
| The sheet level as the view looks up and down (`level.cpp`) | while the map strategy's update has the map in a pawn's hands, the plugin follows that pawn's skeleton; each time it is posed, the spine and every bone below it but `Camera` are turned back about the eye by the `Camera` bone's pitch, so the arms and the sheet in the left hand keep their place against a level view, and 0.61 rad (35°) further down while the folded map is up to read on foot, on the game's own map hold, which has it at the eye; the turn eases in and out over 0.25 s as the map comes and goes, and while the monocular is up, which the map strategy's `MonocularEquipped` (`+0x2D9`) says, so the monocular stays at the eye. `python tools\fc2drive\scenarios\map_look.py` takes pictures from 73° down to 78° up |
| Left mouse held reads the sheet close (`read.cpp`) | the pause service's signal listener sees `startshooting` and `stopshooting` before the player's does; while the map is out a press zooms the view to 0.61 rad (35°, three times closer than 87°) over 0.3 s through the skills' first field-of-view transition, as iron sights do, with the look at 0.19 of its speed. While held, the hold also turns the upper body back about the eye's up axis by however far the look has turned since the press, so the mouse looks over a sheet that stays put; past 0.6 rad, where the sheet's edge reaches the middle of the view, the sheet comes along. Let go, the view zooms out and the sheet swings back in front over 0.3 s; with the map out, the map's own input set answers left mouse let go with `toggleicons` rather than `stopshooting`, so either ends the reading, and `toggleicons`, the map's own use of left mouse, is taken while the map is out; right mouse still brings the monocular up, and over the zoom it takes the zoom over (not yet tried with left mouse held). `python tools\fc2drive\scenarios\map_read.py` takes pictures of it |
| Folded and open (`fold.cpp`) | the map comes out folded, to the fold panel the player stands in, and R, the map's `flipside`, taken in the signal listener, puts it away and takes it out open, or folded again to where the player is then: the pawn's state machine is sent `holsterweapon_now` by `CGOStateMachineDriver::Signal` on `CPawn::GetStateDriver`, which plays the put-away, and once the map's strategy has no wielder the arms are given the next format's set and the map key's own `CGOStateEventInventory::ToggleGadget` takes it out, which reads nothing of its event. Every R also has the game's own `CGadgetMapStrategy::SetMapType` turn the map to its world map and back to its area map, which sends the player `toggle_areamap`, the event the opening mission's tutorial waits on after "Press {flipside} to change the scale of your map" before the story goes on; the icons the layer keeps show on every map type alike. In a vehicle R swaps the folded map in the right hand for the compass and back by the plugin alone, the map staying out for the game: what the hand holds goes down to its stowed place beside the thigh over 0.3 s, the other takes its place, folded again to where the player is, and comes up over 0.3 s, since the game's state machine let a put-away signal pass only once the take-out had played out. Folded, each time the map's skeleton is posed every panel's middle is set on the root, the shown panel square in front and the rest 2.5 mm behind one another, each lying as `kMess` has its place behind: three shifted up to 11 mm and turned up to 3°, the others within 3 mm and half a degree, a badly folded map, the same whichever panel is in front, and the bends set on the stack: on the bottom edge of the shown sheet, the top of the first behind it, the bottom of the second and the top of the third, the top ones turned half round so they loop out past their edge, all of them hidden at a ten-thousandth of their size while the map is open (`preview_hold.py --folded` stacks them alike), and the icons of the panels behind are refused their place, which unspawns them; and once a frame the arms are given arm set 45 by `CAnimationComponent::SetEnum` (`0x11` and `0x12`), as the strategy gives them the monocular's, and 9 open. The set is written into the map's own `iAnimationValue` too (`+0x20` of its equipment), which `CInventoryViewPawn::UpdateEquipAnim` gives the arms as the map comes out and `HolsterMonocular` as the monocular goes down: while the map is put away, the set of the format it will come out in, folded on foot unless R is changing it, 9 when its owner (`+0x14`) sits in a vehicle, so the take-out is that format's from its first frame. Set in the map's data alone, the take-out still started with 9 in the user's game; a save seems to keep the field (inferred). A bank keying `Format` past 0.5, the lowered ones, has the sheet stacked whichever the format; open, the panel to fold to follows the player. `python tools\fc2drive\scenarios\map_fold.py` takes pictures of it |
| The world's paper (`paper.cpp`) | the game's `CGadgetMapStrategy::UpdateMapTexture`, which runs as the map comes out and each time it changes its map type, by the flip or by itself on reaching a town or another area, picks a world map, area map or town plan and puts it on the map's own copy of its material named MAPTOP with `SetMapTexture`. Hooked, it puts the loaded world's paper there instead, the world named by `CWorldDescriptorImpl::GetName` on `CWorldDescriptor`'s instance and the paper taken with the game's own `CPathID` and `CResourceManager::GetResource<CTextureResource>`, only once it is loaded, as the game's update waits too. The game carries the map into the other world as it was, model and all, and it comes out again there. Where the world's name is not found the paper is world 1's in every world, which `fcse.log` says. Seen in game by script: Leboa-Sako in world 1 and carried into Pala, folded and open, and Bowa-Seko in world 2 both after the game's change of world and loaded from a save |
| Behind the wheel in a vehicle (`seat.cpp`) | while `CVehicle::GetCurrentVehicle` has the player seated the map is folded only and the arms keep its own set 9. The map hangs from the body's `Camera` bone there and would follow the view, so each time the map is posed its root is set from the posed body instead: behind the car's steering wheel, its `SteeringWheel` bone, the quad's handlebars too: 14 cm behind the wheel's middle toward the chest, 7 cm right of it and 8 cm above, where the user tuned it in the Jeep Liberty, so every car's wheel leaves it the same room; in a car whose model has no wheel bone, the mission Rover's, 38 cm along the thigh from the hip, 5 cm toward the chest, 7 cm left and 41 cm above the thigh's line. Its far edge is tipped up 50° toward the eye. A bank keying `Format`'s z seats it before the update has seen the player seated, hidden at a ten-thousandth of its size while the body is not yet known. By `Format`'s y it is stowed beside the thigh at the seat, standing on its right edge in the hand, its face out to the right, and on its way up it turns with the hand toward the eye and bows 6 cm out to the right. Held, it drifts as a hand does, a few degrees and millimetres on slow waves, and lags the seat's jolts on a damped spring, up to 4 cm, the seat's acceleration taken from its place each frame. Each time the body is posed while the map is out the right arm reaches the sheet's right edge: the elbow bends in its own plane to bring the wrist to the grip, and the hand turns onto it, leaving the game's own pose for it over the first third of the sheet's way out. R puts it away and takes it out again with the right hand holding the compass in its place, the sheet hidden at a ten-thousandth of its size and its icons with it, the hand turned onto the compass's grip so its dial lies where the sheet would; R again brings the sheet back, folded again to where the player is; the map always comes out first. The hand is kept on the stowed sheet between; left mouse and the level hold are the game's own there. A car's view tips only about 30° down, and looked down that far it takes in the whole sheet. `python tools\fc2drive\scenarios\map_vehicle.py` takes pictures from a Datsun's seat |
| The diamond receiver (`receiver.cpp`) | once a frame, at the end of `CXGame::Update`, while folding has the map out (the compass and the monocular come only with it), it reads `CDiamondsManager`'s list of cases still to open, the one the GPS's `UpdateDiamondLocator` reads (its handle found in that function by pattern), and takes the nearest within 50 m whose entity has no `CPickupDiamond` or one that is pickable, as the GPS does. While there is one it plays the layer's beep through the player's foley, `60 / (130 − 2.2d)` seconds apart: 20 a minute at 50 m, 130 a minute at the case. Its time is the game clock's, so it keeps quiet while the game is paused, and a step past a quarter second, a load, counts as none |
| The map's icons at their places (`markers.cpp`) | the game places each marker's icon by `WorldSpaceToGadgetMapSpace`, on the area map of the cell the player stands in, flat between the sheet's corner bones, and clamps the rest to the edge as arrows. While `ProcessMarker` places a marker of the map, that is answered instead with the marker's spot on the whole sheet, in the frame of the fold panel it lies on, on its flat panel and 2 mm in front of it; the bone the strategy hangs a new icon on (`+0xC0`, the lower-left corner) is that panel's until `ProcessMarker` returns, and an icon spawned before on another panel, a marker that moved across a fold, is hung again with `CEntity::Bind`. So each icon moves with its panel's bow and flex and stays on its spot as the view reads the sheet close (seen in game by script: safe houses, arms dealers and bus stops, shown for the check, sat on their notes on every panel, the bowed ones too) |

`build.ps1` builds it and stages it in `layer\plugins\map-overhaul\`; the game gets it with the layer,
from `jackall-cli mod build` with every other layer installed. Its eight patterns are checked on both
builds with `python ..\..\scripts\verify_patterns.py --uplay <Steam Dunia.dll> src`; the rest of its sites
are addresses the address library maps.

## The full map

`stitch_map.py` joins a world's 25 area maps, `levels\w<n>_<row a-e>_<column 1-5>\mapcompass_mip0.xbt`,
one per level cell, into `work/<world>-map.png`: 5120 px a side at 1 m per pixel, row `a` (the highest
Y) at the top and column `1` (the lowest X) at the left. The tiles go in as stored and meet without a
seam. The picture is the game's own, so it stays local; make it with

```
python mods\map-overhaul\stitch_map.py --world world2
```

The scripts need Pillow, numpy, scipy and matplotlib, and a Release build of `jackall-cli`.
