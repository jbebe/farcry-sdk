# Map Overhaul

Purpose: A realistic map in place of the game's drawn one, and no GPS: a used military topographic sheet held open in both hands.
Stage: active

## Features

- [done] World 1 as a NATO-style topographic sheet from the world's own data: tints, contours, roads, buildings, names - user: "perfect"
- [done] The previous owner's ballpoint notes: G.P. guard posts, S.H. safe houses, A.D. arms dealers, bus stops, place remarks
- [done] The sheet on each world map, the picture the bus-stop, desk, wall and rolled maps show
- [scrapped] The sheet on the 25 area maps and the detail maps as town plans - the held map shows only its paper, so nothing showed them; user 2026-12-01: "of course drop the dead textures"
- [done] No player arrow on the map - seen in game
- [done] No GPS in the hand or on a vehicle's dashboard - seen gone in game from an old save
- [done] Whole sheet held open in both hands, 3x3 fold panels, below the level view - 62.5 cm at 1:3 600 (d717551f); user 2026-11-29: validated and working; then the right hand: user 2026-11-29: "the index finger is curled", the edge not in the valley of thumb and index, the sheet bobbing against the fingers, "mirror the left hand" - the right hand mirrored from the left on the sheet each pose, both brought in together where an arm cannot reach; user 2026-11-29: "works perfectly"
- [done] The sheet stays level as the view looks up and down, letting go while the monocular is up - seen by script only; the monocular: user: "monocular is fixed"; by the arms alone, the shoulders and the rest of the body keeping the game's pose as the notebook's hold does - user 2026-11-28: "only keep the arms movement fixed"; works, user 2026-11-28: "it works flawlessly"; user 2026-11-29: validated and working
- [done] Carried folded while running and sliding, the user's "good, it makes it more compact"; now the folded format's stack, in either format
- [done] Left mouse held reads the sheet close, the monocular during the zoom too - user 2026-11-29: validated and working
- [done] Only the mission targets' icons, each fixed on its fold panel - the game's own icons for now; jitter #40
- [done] Flat panels creasing sharply at the folds, the rounding taken out - user: "good"
- [done] The paper's picture at 2048 px, half - user: "good"
- [done] The paper lit by the world's light - seen by script; user: "the map is too bright", toned from 0.5 to 0.35; user: "all works perfectly"
- [done] Two formats: the sheet folded down to the fold panel you are in, out by default, held at its edges in both hands, all nine panels stacked; R puts it away and takes out the other format, folding to where you are now; left mouse reads either close on foot; running carries it folded - user's design, "you have all the important bits nailed"; R: user: "the cycling is perfect"; the take-out: user: "All works well now"
- [done] In a vehicle, the folded format only, held up over the right knee in the right hand so the view looked down as far as it goes sees it whole, the left on the wheel, R putting it away and taking it out folded again to where you are; left mouse left as the game has it; every car seat alike; swinging up from beside the thigh with the hand in 0.4 s, drifting and giving with the car's jolts - user's picks; user: "the whole car part is now good and verified and works"
- [scrapped] The full sheet on the game's desk map mesh, the running carry on its rolled map, the folded format on the magazine mesh - user: "ignore the model changes", since it needs the map's own model rebuilt
- [done] The full sheet more papery: worn along its folds, rubbed, creased and wrinkled, the most where they cross, painted; the top-right corner curling back 4 cm under its own weight, a dog-ear when folded - the user's picks, the wear moved from the edges to the folds and the curl deepened at the user's word; user: "Everything looks good now"
- [done] The folded map badly folded: loose printed loops at its top and bottom where it folds round, three of the sheets behind the shown one sticking out up to 11 mm and 3 degrees, the same each time - the user's picks, the loops at the user's word; user: "Everything looks good now"
- [done] A compass, the multiplayer one (compassmulti.xbg), in place of the GPS, a save's too, no GPS icons or arrows on it, its needle holding north, its card swinging slowly round to north on a damped spring as you turn (the user's pick, simple): on foot with the small map, the game's own map hold, the folded map in the left hand and the compass in the right; running with the big map too; in a vehicle R swaps the right hand between the small map and the compass, held over the knee, the map first - the user's design and picks; user: "everything looks good except" the small map 5 cm nearer, the compass 5 cm lower in the hand, both held lower than the horizon, done; user: "it all looks better now" but the GPS's map screen, gone, the left hand out to the folded edge, the glass dimmed; then 1 cm lower; user: "all works perfectly, only the car compass is not visible yet"; in a vehicle R swaps them by the plugin alone, the card slowed; user: "Now its all good"; a save made with the compass out in a boat loaded both the small map and the compass, stuck in the right hand once the map was away, user 2026-12-01: "cycling to the compass fixes the compass bug" - a compass left in the hand by a save given back to the game, so the load comes back to the small map, as a save with the full sheet out does, user 2026-12-01: "acceptable in my book"; the save's compass given back left the game's arm raised, which showed through R's swap in a car as half out, back and full out, fixed by the hand making the whole swap on its own, user 2026-12-01: "the double move is gone"; in a boat R keeps the map's own put-away and take-out - the car's swap, tried there, took the swamp boat's sheet toward the eye and the fishing boat's hand into its wheel, user 2026-12-01: "use the equip/unequip anim of the map for the cycling to the compass and back"; R in both boats on the map's own anims, user 2026-12-01: "everything else perfect"; the sheet in a car held from the steering wheel, where it lay in the Jeep Liberty, after a place set from the thigh lay differently in each car - the user's pick: "the steering wheel is what needs to limit the position of the map/compass" (2026-12-01), user: "all cars work perfectly now"; the quad on its own banks as a boat, its sheet having been missing and its compass without its swap, R there swapping them as in a car, the hand down out of view and up, user 2026-12-01: "All works perfectly now about the things we covered"; the fishing boat's R the same, the hand back toward the body clear of its wheel, user 2026-12-01: "it finally works. all of it."; before that 5 cm nearer the chest, 7 cm left and 13 cm higher, clear of the jeep's wheel, the user's numbers (2026-12-01)
- [done] Road signs plain white, no arm coloured toward the job in hand, from the signs' archetype fragments - user 2026-11-28: "it should never show anything with any color, just the plain white"; works, user 2026-11-28: "road signs fixed"
- [done] The map hidden while put away, where the game hangs it at the side and the sheet's size reached into the view as a black rectangle (holding the full sheet, taking a malaria pill, taking a mission's documents) - user 2026-11-28: "you need to hide the map"; the rectangle was the hold bending the body, gone with the arms-only hold, user 2026-11-28: "it works flawlessly"
- [done] The map in a boat on the boat's own stock animations, only what the hand holds changed: the sheet shifted into the stock pinch, the fishing boat's right hand at its right edge, the swamp boat's left at its left; R putting it away and taking the compass out with the boat's own clips, in that hand, the sheet hidden meanwhile, that hand turned at the wrist only while it holds the compass, as far as turns the compass's dial square to the eye - user 2026-11-29: "the boats should use the original animations with the new map and compass", the grip, "cycling between the compass and map should play the take out bring in animation", the compass in the left hand on the swamp boat, the compass facing the eye, the swamp boat's sheet 5 mm off the fingers; user 2026-11-29: "it works perfectly"; the take-out with no frame of the sheet at the eye, user 2026-11-29: "perfect"
- [done] World 2 sheet - the same choices as world 1: Bowa-Seko as sheet 4, south of world 1's, its grid going on; its own world map and paper, the paper still 2048 px - user: "keep it 2048 instead"; the game carries the held map into world 2 as it was, so the plugin has the game's own map texture update put the loaded world's paper on the one model - the user's pick (2026-12-01): one model, the engine's own texture swap, the game's map levels left switching underneath; seen by fc2drive in world 1 and carried into Pala, after the change of world and loaded in world 2; user 2026-12-01: "everything seems to be working"
- [done] A diamond receiver in place of the GPS's diamond light: on the belt, heard not seen, it beeps for an unopened case within 50 m, from 20 a minute there to 130 a minute at the case, faster evenly, quiet while paused, with the phone's message alert (00455cff, in the layer's own bank 00f80002) - the user's picks; chosen over map marks, which need searching fallen soldiers; beeped on GOG in the user's run, then user: "make it 20 bpm at 50m and 130 bpm at 0m"; the case's own 5 m beep silenced at the user's word; the opening mission's objective and two tutorial hints, which sent the player to the GPS's light, tell of the receiver in every language; beeping only while the map, the compass or the monocular is out, on foot or in a vehicle - user 2026-11-29: "the receiver should only beep when the map/compass/monocular is out, either on foot or in a vehicle"; user 2026-11-29: "everything else sounds good" but R on foot set the beep off each time, fixed: R's put-away and take-out count as out; user 2026-11-29: "Everything works now"; the objective and the first hint tell the player to take out the map, which only the later hint said - the user's pick (2026-12-01)
- [postponed] A few important map icons in the new map style, the game's own replaced - user: "Keep the mission trackers the same for now"
- [done] The opening mission's map tutorial completes, the story's phone call coming: R tells the game the map's scale changed, as its own flip did - user: "check the map tutorial so the tutorial completes"; user 2026-11-29: validated and working
- [done] The phone with the map out, on foot and in a vehicle - user: "I tested the phone in every situation, it works"
- [new] Each world's paper as data: one MapOverrides entry (Map mapcompass.png, ResPath the world's sheet) in each world's Map.xml fragment, in place of the UpdateMapTexture hook - cheaper-route sweep 2026-12-09, likely
- [new] No dashboard GPS in old saves as data: gadgets.Equipped.Compass_Vehicle edited as CompassSingle is for the hand, in place of the AttachToSeat hook - cheaper-route sweep 2026-12-09, likely
- [scrapped] Mast (cell tower) notes - user: useless info
- [scrapped] Guard posts' supplies and gun counts - G.P. only, the user's pick

## To validate
- With the map up, left mouse held brings the sheet close to read

## Approvals

- played: 9bc58bad 2026-12-01 - "yes its hold", over the dead area maps and town plans dropped, the held map seen by fc2drive showing the sheet in world 1; "from my end all is validated" at 894424bd
- page text: 894424bd 2026-12-01 - "I read the page"

## Checks

- reach: 9bc58bad 2026-12-01 - since 82aa8fbb ; the passes since 82aa8fbb and since 11f7cd10, the user: "reach is done"; the cleanup before release changes no behaviour, its layer byte-identical; 9bc58bad drops textures only UpdateMapTexture shows, which the paper hook never calls
- simplify: 9bc58bad 2026-12-01 - since never released; 9bc58bad only removes code; four reviews over the whole mod: engine helpers and constants into engine.h, the dependency index parsed once, the world's water and peaks cached, dead code and history comments out; the vehicle flags left as they are, being the user's tuned vehicle work, and the duplicates shared with other mods left

## Release order

- after fcse-1.5.0
- after jackall-1.10.0
- after vortex-0.8.1
- once released: Stage maintenance - the user's pick (2026-12-01)

## Collisions

- inventory-overhaul: fixed by 137373d1 and 9e951c86, and by building its notebook without this layer - patterns start past its hooks on the pause listener and the map's Update; its notebook copies the map's banks from the install, which this layer remakes
- DevTools: fixed by 137373d1 - the pause listener pattern starts past its hook on the entry
- flashlight: fixed by 137373d1 - the pause listener pattern starts past its hook on the second instruction
- 0x0071AE70: stacks - the input dispatcher every mod with a control mid-hooks; FCSE stacks same-address hooks
- aiming-overhaul: merged by JackAll, no shared field - both edit the player archetypes in entitylibrary.fcb (26 files); this mod clears archGPSVehicleArchetype, Aiming Overhaul sets fWalkingAcceleration and fWalkingDeceleration
