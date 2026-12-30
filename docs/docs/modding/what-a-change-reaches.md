---
sidebar_position: 16
---

# What a change reaches

A mod is built and tried in one situation: on foot, with a rifle, in daylight, on a fresh load. The
game runs the same systems in many others, and a change reaches all of them. This page lists, system by
system, the situations where Far Cry 2 runs a system differently from that usual case. Check a change
against its system's sections, against [Every change](#every-change) and against
[Mission scripts](#mission-scripts).

:::info[Seen in game]
Every situation here is seen in game (GOG v1.03), except lines marked "read from code" and the
[Mission scripts](#mission-scripts) section, read from the scripts and the engine. Where the engine's
reason is known, the linked page has it.
:::

## Every change

- **Saving and loading.** A save keeps engine state a mod may change: the pawn's first-person bit, and
  with it the input listener the engine adds only while that bit is set; a car's sound-slot ids and the
  state of its parts; the map's compass entity and the vehicle GPS handle; a gadget's arm animation set
  (`CEquipmentBase::iAnimationValue`), so a set only a mod's data has clips for leaves the gadget
  unseen in that save once the mod is gone (seen in game). The game restores a save's
  state after a plugin's own load work, so a value written during the load is overwritten. Try a save
  made in the mod's own state (third person, notebook out, leaning), loaded twice, and a save made
  before the mod and with its previous version. A value a save keeps cannot change once a mod is
  released: a sound id written into a vehicle's slots stays in every save made with it. An entity a
  plugin spawns and binds to the player is saved with the player and comes back on load, next to the
  one the plugin spawns again. A load over a running game first unloads its world,
  `CXGame::UnloadWorld` (Steam `0x10658AF0`), which frees every entity: a skeleton, pawn or entity pointer a plugin keeps across frames is dropped there, or a pose or
  update hook reads freed memory. A flag or eased value the plugin keeps about the old world (a gadget
  out, a key press under way) is reset there too, or it acts in the loaded game's first frames. The
  bus to the other world and a mission restart unload the same way. See
  [Loading a save](../engine-internals/loading-a-save.md).
- **A new game.** Some lists are built once at launch (the buddy missions' property lists), so a
  change to them reaches only a new game; a new game's clock starts at a fixed hour.
- **A setting changed mid-game.** The Mod Configuration Menu changes it while draws and sounds are in
  flight: a draw can read a hook pointer as it is cleared, and a sound already started must still be
  allowed to stop. A pause page the menu keeps is not rebuilt by itself. An engine state a feature
  holds back, such as a scope's swap of the gun's parts, is handed back mid-use when the feature is
  switched off, and the engine acts only on a change of it, so it is handed back marked as it was.
- **Difficulty.** Easy, Normal, Hardcore and Infamous change health, the last bar and healing. A save
  keeps the player's health as a number, so a mod that rescales the maximum it is measured against
  loads an older save at another share of the bars. On
  Infamous the stock game never plays the critical healing animations, because its counters name a
  bleed-out curve no library holds; UFCP restores them.
- **Every world and library.** World 1, world 2, the DLC and the test range each have their own entity
  library, and many archetypes have `.Persistent` and multiplayer twins: a data edit is written for each.
- **The test range is not the campaign.** Soldiers spawned without guard posts are blind for about
  7 s, and travelling from world 1 to the range crashes the GOG build. A result on the range is checked
  again on the map.
- **Our other mods on the same code.** FCSE stacks hooks on one address, but a byte pattern that starts
  inside another plugin's hook bytes does not match once that plugin is in. `scripts/collisions.py`
  lists the shared sites.
- **Our other mods on the same file.** A layer file shipped whole replaces every other mod's copy:
  controls, `hud.mgb` and its dependency lists, `gamemodesconfig.xml`, particle libraries, the merc
  brain, a MOVE graph. JackAll merges fragments of these, `.gosm.xml` state machines included, one group,
  state or track at a time by its `FullName` ([fragments](/jackall/fragments)).
- **Shared namespaces.** Sound ids, `.spk` names and MOVE values are one space across all mods: see
  [Claimed MOVE values](./claimed-move-values.md).
- **An older installer.** A layer written in a format JackAll changed, such as MOVE fragments in their
  new form, needs that JackAll or the matching Vortex extension, and nothing in the archive says which:
  an older one may install it without an error and play the wrong animation. The release readme and
  the page text name the minimum.
- **The layer without its plugin.** A layer's data is in the game whether its plugin runs or not: the
  game started through its own exe instead of FCSE, an FCSE too old or too new for the plugin, or a
  part of the plugin switched off because a hook could not be placed. What the plugin was to hide,
  fill or redirect is then shown as the data has it: a HUD element left visible in its package lay
  over the whole screen for good (seen in game). Data is authored hidden or stock, and the plugin
  turns it on.
- **Community mods alongside.** A mod that ships a whole `patch.dat` (Realism Plus Redux) replaces our
  layer unless it goes in through the installer. Redux, Realism Plus and Scubrah's patch each ship
  their own `weapons.gosm.xml`.
- **GOG and Steam.** On GOG the address library resolves only functions it knows; a hook on any other
  address resolves to nothing and is silently skipped. A run on Steam proves nothing about GOG.
- **Display.** dgVoodoo, a DLSS injector or ReShade put a device of their own between the game and
  Direct3D, so a hook on Direct3D's own interfaces sees nothing; the engine's device class is reached
  either way. Alt+Tab, a resolution change and a full-screen toggle reset the device, and resources in
  `D3DPOOL_DEFAULT` are freed and made again around it. The HUD has a widescreen variant and a copy per
  language.
- **Hardware.** A per-frame cost that fits on one GPU can overrun on another; with v-sync at 75 Hz a
  1-2 ms overrun halves the frame rate. The stock game crashes at start on 32 or more logical
  processors (UFCP fixes it).
- **Time racing or jumping.** Sleeping on a bedroll runs the clock fast: the time scale follows the
  bedroll's curve every frame until the wake hour, so hours pass in seconds. Bus travel sets the time of
  day outright, a jump. A mod that follows the game clock sees it race or jump, and one that smooths
  per frame takes a large step (read from code). See
  [Time of day](../engine-internals/time-of-day-and-lighting.md).
- **The game's own text.** Objectives and tutorial hints name the devices and keys they teach: the
  opening mission and two hints send the player to the GPS's flashing diamond light (`A1BU00_07_ABM_01`,
  `TU30_MESSAGE`, `TU43_MESSAGE`). A mod that takes a device away or changes it rewrites those lines,
  in every language.
- **A new act.** Act 2 is world 2, reached through the ordinary world change with the player's state
  kept; world 2 loads its own library and sectors, so state a mod keeps per entity or per world starts
  over (read from code). What the player carries arrives as it was: a gadget whose archetype differs
  per world keeps world 1's until a save is loaded (seen in game). See
  [World loading](../engine-internals/world-loading.md#what-the-player-takes-along).

## Player states

- **Full-arm animations**: the critical heal, repairs, doors, getting into a vehicle, ladders, the hang
  glider, computers. They run their own camera framing and arm animation, so anything drawn in the
  arms, or a changed field of view, reaches them.
- **Mounted guns.** The camera reports the player on foot while on a mounted gun, and its recoil runs
  its own path. A change to the gun in the hands must leave it out or handle it.
- **Vehicle seats**: the driver's hands are on the wheel; a passenger's weapon has its own recoil path;
  turrets, boats and the hang glider each take the camera. The opening taxi ride is a passenger seat.
- **Movement banks.** Sprinting, walking, crouching, jumping and landing each have their own arm
  animations, with the hands in other places.
- **Bones the animation skips.** The engine does not pose every bone of the player's arms anew each
  frame: with the Star .45 held still, some go unposed on about one frame in twenty (logged in game,
  GOG). A pose a mod adds after the animation finds those bones still holding its own last write, so
  it starts every bone from the animation's last pose of it, or the arm shows the game's own pose for
  that frame.
- **Gadgets in the hand.** The map, the monocular and the phone hang from the same bones as a gun, so a
  hook that takes every equipped item for a gun moves them too. The monocular is a gadget with a zoom of
  its own, not a gun with sights.
- **A gadget put away stays shown.** The game hangs a put-away map gadget on the body, still drawn,
  and taking a malaria pill or a mission's documents brings that place into view, so a held model
  bigger than the game's map shows there: Map Overhaul's sheet, Inventory Overhaul's notebook.
- **The camera taken away**: a cutscene, a load, a vehicle, a mounted gun. An offset a mod keeps (a
  lean, a lowered gun) must end there and not come back on its own. A state written only in the
  player camera's update, such as a view narrowed or a mouse slowed, outlives it there, by a
  cutscene camera, a death or a load, unless the places that read it let it lapse.
- **A camera away from the eye**, such as DevTools' free camera, sees the player from outside while
  every player state runs on, so a change that swaps the player's models for one state reaches it.
- **Third person.** Pickups, doors, the briefcase and the medicine box wait for animations only the
  first-person view plays; the HUD's crosshair shows only for a first-person wielder; out of first
  person everything the player carries is seen; the body runs the NPCs' animation states, which have no
  crouch-walk.
- **Other states that take the input or the view**: a malaria attack, a buddy rescue, the player's
  death, sleeping.
- **A cheat flag held for a while.** GodMode and IgnorePlayer are fields of the game profile, not of
  the player, and a profile reload writes the file's values back over them. A mod that holds one
  restores it on every way out of its window: a load, a world change, a death, a quit. See
  [Cheat flags and economy](../engine-internals/cheat-flags-and-economy.md).
- **The weapon's safe mode** (the tutorial and two missions, and a door): the game lowers the gun and
  refuses fire and aim, so an offset of a mod's own adds to its lowering, and one that waits for fire
  or aim waits through it.
- **Death and what follows.** Running out of health ends one of three ways: a buddy rescue (the fall,
  the buddy's arrival, the heal), a scripted death, or no rescue, with its own variants in water and
  from a vehicle; each takes the player's pose, view and HUD its own way (read from code). See
  [Player death](../engine-internals/player-death.md).
- **Swimming.** The swim update is what kills a drowning player, and death in water takes the drowning
  ending (read from code).
- **Malaria over a playthrough**: attacks come and pills run out, and missions switch the pill mode and
  set off blackouts (read from code). See [Malaria](../engine-internals/campaign.md#malaria).
- A facing set on the player's body is undone the next frame; a turn goes through the look.

## Input and controls

- **Each place has its own action map**: on foot, driving, a mounted gun, the safe houses, and the
  armory and other rooms without guns (`common_briefinginteraction`). A new control goes into every
  map it should work in; an on-foot binding does nothing in the others. See
  [Presentation and input](../engine-internals/presentation-and-input.md).
- **One press per map.** A key bound in two active maps arrives twice, so a toggle reads the key's
  level, not its presses.
- **One map edited by two mods.** JackAll merges two layers' copies of one action map binding by
  binding, so a key one mod moves and a binding the other adds both hold (read in a merged patch). A
  copy put in by hand replaces the other mod's.
- **Where an on-foot control is dead.** The maps of a ladder, the hang glider, a mounted gun, a downed
  buddy and a malaria attack do not import `common_gameplay`, so a control bound there does nothing
  in them; swimming keeps the on-foot map, so it still fires in water (seen in data).
- **Fixed keys.** E and Q for the machete finish and the watch cannot be rebound. Moving the use key
  moves leaving vehicles and mounted guns and healing a downed buddy with it.
- **A key taken over in one state.** A mod that gives a key a new use in one state, such as sprint
  while aimed for a held breath or a focus, takes the stock use there too: the press that left the
  sights by sprinting is refused for every gun with that state, not only the one the feature is for.
- **A mode held open until a close.** A mode one plugin opens and another follows, such as a selector
  that raises the gun and blocks the trigger, outlasts what should end it unless the opener closes it
  on every way out: a gun change, death or a load, a car, a passenger seat left or changed, a heal, a
  grenade, a gadget.
- **A key tap held back to its release.** A reload moved to key-up, so that holding the key can open
  an accessory view on a gun that takes accessories, waits for a release a map change, a vehicle, a
  menu or death may swallow; the held tap is cleared on each of those, or the reload fires late or
  never.
- **A gadget's action map under another.** The watch's unequip pops the dial's map only while it is
  the top map, so a map pushed above it before the watch leaves the hand, a plugin's own lock or
  another system's, leaves the dial's map on the stack: no walking and no looking (RE-verified).
  Popping it by name takes it from anywhere in the stack.
- **The pause menu** listens before the game and keeps keys such as Tab for itself.
- **Missions name keys**: the opening's tutorial says "Press R to change scale" for the map.
- **A gamepad** has its own look curves.

## Weapons and gadgets

- **Every class**: sniper rifles, launchers (the Carl Gustaf's barrel sits in its own view), shotguns,
  pistols, the machete, throwables, the dart rifle, the flare gun, the DLC guns and the crossbow, the
  monocular. A scope or zoom is named from the equipped weapon; the machete's swing moves into a depth
  range of its own.
- **Weapon states**: jammed, reloading, a bolt or pump gun's cycle after a shot, broken, switching. A
  gun on the ground cannot be picked up while the one in hand is jammed, and the stock game forbids a
  switch during a cycle.
- **A shot's after-effect outlasting the gun**: something a shot sets going that eases off over a
  second, such as the arms knocked back, lives on through a switch to another gun, a heal, a gadget,
  a vehicle or a load, and is read against whatever is in hand then, unless it is dropped there.
- **A gun's properties written while it is in hand.** A weapon's properties are shared by every
  holder of its archetype, soldiers included, and a load can free them: a value written back through a
  pointer kept from before the gun in hand changed can land in freed memory.
- **A sight swapped while the gun is held.** A mod that changes a gun's sight sets that sight's data
  keys on the gun's instance and clears only the keys it knows; a key another mod puts on the
  archetype shows through on every sight the instance is given, unless the swapping mod clears it too.
- **A state another mod switches on by message.** A pose or a refusal one plugin holds while another
  plugin says so lasts until that plugin says otherwise, so a load, a death or a gun change has to end
  it, on the sender's side or the holder's.
- **A gun drawn where the game hides it.** Down a scope the game shows only its sight picture, so a
  mod that keeps the gun drawn there meets what the hidden gun did unseen: a scoped rifle's fire
  animation throws it several centimetres back toward the eye within a few frames, and the gun's own
  glass and reticle are drawn in a later pass than its body.
- **A gun variant the fragments do not cover.** A mod that edits the archetypes of a gun reaches only
  the variants its fragments name: a DLC's or another mod's variant of the same gun draws the stock
  model, while a plugin that knows the gun by its archetype's name treats it as the modded one.
- **A model written over a stock path.** A model replaced under its stock path is drawn by every
  archetype of every library that names it: soldiers', dropped guns', the shop's, pickups' and other
  worlds'. Each must list the parts the model now splits out, and a library the layer does not edit
  draws the model without them.
- **A value written into the pawn for the gun in hand.** A field a mod sets every frame for the
  current gun, such as the iron-sight field of view or the raise time, outlives that gun across a
  swap or a world unload unless the mod puts the gun's own value back.
- **A copy of a gun's shared data.** The weapon properties repository is built once at start-up and
  never frees an entry: unloading a gun's properties only lowers a use count (RE-verified). A
  plugin's copy of a gun's shared fire data, and the pointers it holds, stay good across loads and
  the bus to the other world.
- **A part on a moving piece of the gun.** A part that rides a bone the reload swings, such as the PKM's
  feed cover, turns with it and can end up behind it from the eye while it stands open.
- **A small part close to the eye, through a shot.** A part added to a gun and fitted to its own few
  centimetres, such as a rear sight just ahead of the eye, goes undrawn while the shot throws the gun
  back, as the engine culls it whole by its bounds
  ([part bounds](../file-formats/xbm-xbg.md)).
- **A shot moved to the barrel.** A hook that moves where the player's shots start and point reaches
  every shot of the gun in hand: a shotgun's pellets, the spread at the hip, a second fire mode.
- **A shot's origin taken from the drawn camera.** The drawn camera is not always at the body: under
  Third Person it is behind the shoulder and under DevTools' free camera it is where the player
  flew, so shots started there start behind the shoulder or far from the player. The engine's own
  origin, the view's bone, stays with the body, and a mod moves that.
- **Attachments as model parts a plugin hides.** Parts added to a gun's archetype are drawn on every
  gun of it, soldiers', pickups' and the shop's, wherever the plugin that hides them is not running:
  the layer installed without its plugin, or a hook the plugin could not place, shows them all.
- **A gun's fire data swapped for a copy.** A plugin that points the player's gun at its own copy of
  the shared fire data takes that gun out of reach of anything else that edits the shared data at
  run time, and a copy made while another plugin has the shared data edited keeps the edit.
- **A gun is many archetypes**: the weapon, its properties, the pickup on the ground and its
  multiplayer twin, the shop's and Mike's rusty variants, `.Persistent` copies, the DLC copies, its
  MOVE branches, depload entries and sound banks. Anything found by name misses some of them.
- **Sharing a rig.** A gun given another gun's animation set takes clips from the donor.
- **Borrowing another gun's fire data.** A gun given another gun's sounds or muzzle stims takes what
  the donor has in the installed data, so a mod that edits the donor, its sound or how far soldiers
  hear it, changes the borrower as well.
- **A gadget's banks replaced by path** reach every use of that gadget: the watch's eight banks play
  for a bed's sleep as well as for a mod's own raise.
- **A gadget raised by a plugin and then saved.** A quicksave or the pause menu's save keeps the
  inventory's lock and the equipped gadget, while the plugin's own state of that raise is gone after
  the load.
- **A gadget a plugin raises over another, or that the player switches away from.** A held map,
  notebook or monocular swapped out and restored later starts over in its own state (the map's mode
  and zoom, the notebook's page), and a plugin's raise that the player ends with a weapon key runs
  the gadget's own unequip, not the exit the plugin drives (its action map, its time scale).
- **World objects react to impact level**, not to bullets: red and yellow barrels, the outposts'
  molotov and grenade stations, ammo boxes. See [Stims and damage](../engine-internals/stims-and-damage.md).
- **One machete death for every machete kill.** The player's sneak attack, the E finish on a downed
  soldier, a buddy's mercy kill and a soldier's machete on the player all end in the victim's
  `HMRKilledByMachete`, so an edit meant for one reaches the others. The sneak attack's sinks sit in
  `AllowAttackInstant`, every pawn's weapon mechanics.
- **A finishing move started where the game never started it.** The two-handed machete finish sets
  forced displacement, a cinematic camera and its action map, which the game only ran from a deliberate
  press over a downed man; started from a sneak attack it can be cut short in ways the game never met.
- **Impact level is also penetration.** A bullet loses each material's `iPiercingResistance` and goes
  on while 1 is left, so a higher level carries a shot through a body, a bush or thin cover into what
  stands behind, with its weapon's hit severities. See
  [Stims and damage](../engine-internals/stims-and-damage.md#range-and-penetration).
- **Not every hit spawns a puff.** A change hung on the bullet puff misses a soldier's bullet that hits
  a comrade and every later hit of it, a second hit in a row on one body and a hit on the shooter
  himself, and it reaches the ambient random shooters' hits too. See
  [Stims and damage](../engine-internals/stims-and-damage.md#range-and-penetration).
- **Muzzle flash and light** belong to the gun, so they reach every shooter, soldiers included. See
  [Muzzle flash](../engine-internals/muzzle-flash.md).
- **Two guns of one class.** The stock game selects guns by class.
- **Hit locations and cartridges** are data for every shooter: a change to damage reaches soldiers,
  buddies and the player alike.
- **A gun's hit severity decides before its damage does.** The AS50's torso hit kills outright, and
  each hit from the Dragunov, Desert Eagle and M1903 runs the going-down decision whatever health it
  leaves, so a change to damage or to the hits a kill takes does not set the count for those guns, the
  dart rifle or the LPO-50. The severity is the gun's the shooter has equipped when the stim lands, not
  the one that fired, so a mounted gun takes the carried gun's (read from code). See
  [Stims and damage](../engine-internals/stims-and-damage.md#soldiers).
- **A bullet through cover hits a level lower.** A count of hits tuned in the open gains one behind a
  bush or glass (read from code). See [Stims and damage](../engine-internals/stims-and-damage.md#range-and-penetration).
- **Gun copies another mod adds.** Realism Plus adds its own copies of some guns to
  `generated\entitylibrarypatchoverride.fcb`, which loads last, so a layer that edits the world
  libraries' guns does not reach those copies (read from its files).
- **Wear over a long run.** A gun starts at reliability 1000 and each shot takes its maximum ÷
  `iClipsForSelfDestruct` ÷ the magazine off; a reload rolls for a jam, and at 0 a breakable gun
  breaks and leaves no pickup when dropped. A gun late in a run is not a fresh one. See
  [Cheat flags and economy](../engine-internals/cheat-flags-and-economy.md).

## Pickups and inventory

- **Where a gun comes from**: the ground, the armory wall, a safe-house crate, the shop. Each goes
  through its own code. The armory's pickup and a soldier's dropped one give the same weapon
  archetype; only the pickup tells them apart, the armory's respawning (`fRespawnTime` above 0, the
  engine's own test in `CPickupWeapon::Pick`, read from code).
- **A value kept on a gun's entity** lasts as long as that entity. A gun dropped and picked up again
  is a new entity: `CInventoryViewPawn::DropWeapon` makes a pickup and removes the gun, copying only
  the engine's own state onto the pickup (reliability, jams), and `CPickupWeapon::Pick` makes a new
  gun from it (read from code). A plugin's own values cross only if it copies them both ways. A gun a
  mission takes away and gives back is new too, and a new gun can take a freed gun's address.
- **A locked inventory.** Safe houses and headquarters keep the player's guns put away: the engine's
  own switch refuses there, while a gun drawn at once, as a pickup draws it, comes up in the hands
  and will not fire. A mod that draws a gun checks the lock on every path, with or without a gun in
  hand.
- **A dropped gun** dropped straight lands a long gun on its edge; a pistol lies too small to offer
  the use prompt.
- **Special weapons** such as the Carl Gustaf cannot be made again from a stored record.
- **Belt items**, Jackal tapes, syrettes and diamonds each have their own rows; a tape plays in the
  Jackal tapes' slot.
- **Item text** comes from the string tables, in every language.
- **The shops over the campaign.** Missions unlock what the weapon shop sells and manuals add accuracy
  and reliability, so a late save's armory and guns differ from a fresh one's (read from code). See
  [Cheat flags and economy](../engine-internals/cheat-flags-and-economy.md).
- **A purchase with a gun in hand.** The shop's screen is up in play, so what the player buys changes
  the wallet while the gun is held; a mod that reads the bought list sees it change mid-play, not only
  at a load. During a load the player has no wallet for a few frames, which a per-frame read must not
  take for "nothing bought" (read from code).
- **An item added to the shop** has no `<Summary>` entry unless the mod adds one, so the pause menu's
  Upgrades page never lists it (read from code). Another mod editing the shop ships the same
  `WeaponBazaar` block, merged with this one row by row.

## Vehicles

- **Who drives**: nobody, the player, or the AI. Steering, the speed limiter and the boost follow the
  driver, and the AI's driving was tuned on stock physics. A chasing AI car's catch-up boost multiplies
  the engine power and gearing in place, so a mod writing either each step takes it away. See
  [Who is driving](../engine-internals/vehicle-physics.md#who-is-driving).
- **Near the player only.** The game updates a car's sound and parts only near the player, so a change
  keyed off those updates reaches a far car only as it nears, in view.
- **NPC-driven cars** play their engine from road speed over pretend gears, not from a real engine.
- **In the car is not at the wheel**: a passenger or turret seat runs the car with someone else, or
  nobody, driving.
- **A seat holds the body out of the near depth range.** The driver's and the gunner's states take
  the player's body and gun out of the range that draws them in front of the world, once, as the
  state group is entered. A mod that changes the view mode while seated brings the range back, and the
  legs are drawn over the wheel until the player gets out (seen in game). See
  [first-person aiming](../engine-internals/first-person-aiming.md).
- **A seated pawn has no velocity of its own**: carried by a car, the player's pawn reports none, so a
  speed read off the pawn sees a moving car standing still.
- **Every model differs**: wheel radius, mass, redline and the order of the wheels in the model. A
  number made on the Datsun fails on the Land Rover, the ZIL and the Unimog.
- **The gearbox** shifts whenever the car is not reversing; a stand, reverse, a hill, top gear and the
  redline each behave apart.
- **At the limit**: hard braking on a slope in a curve.
- **Distance models.** A car switches to simpler models with distance, and a placed car keeps a fixed
  paint index.
- **Saved parts.** A car's parts are saved by state, and the saved state is applied only when the part
  count matches the model's.
- **Archetype sounds** reach every car of that archetype.
- **A new driver mid-drive**: a car is stolen, a buddy takes the wheel, or the player leaves an AI
  car. The game resets the limiter, the steering mode and the boost when the driver changes, while a
  value a mod read stays the first driver's (read from code).
- **A car at rest**: Havok stops stepping a body that has come to rest, so a hook on the physics step
  does not run for a parked car until something wakes it (read from code).
- **A car destroyed, or a save loaded**: a new car can take the memory of an old one, so a mod's state
  kept by address names the new car with the old one's values (read from code). A record a mod drops
  while its car lives, a parked car Havok has stopped stepping, takes the mod's own values for the
  game's when the car is next seen; the car's destructor says when it is truly gone. See
  [A car's end](../engine-internals/vehicle-physics.md#a-cars-end).
- **A car spawned during play** by a script or a spawner is new to a mod that pairs cars as they
  appear, and may already be moving or in the air when it is paired (read from code).

## NPCs and AI

- **Alert state at the stimulus**: idle, alert or fighting; a guard on the phone or talking; a sleeper,
  whose vision is off. Every perception rule depends on it. See [AI](../engine-internals/ai.md).
- **Concealment**: bushes, grass on curved ground, a barrier hiding all but head and shoulders, a crest,
  shade, a lamp, fog, a sandstorm. Each is its own branch of the game's sight code.
- **Soldiers in vehicles**: at the wheel, on a turret, as passengers.
- **Launcher soldiers** choose their weapon when they draw.
- **The AI on mounted guns and turrets** may fire with its target's distance never measured.
- **Buddies** are NPCs: a change to soldiers reaches them.
- **Patrols come back as new ones.** A ghost patrol that respawns spawns a new vehicle rather than
  restoring the old one, so state a mod kept on the old one is gone (read from code). See
  [Garrisons and patrols](../engine-internals/ai.md#garrisons-and-patrols).
- **A patrol's car and crew come from two lists.** Another mod may change the car, the crew or both,
  and JackAll merges two mods' `Passengers` lists into one, so a crew can outgrow the seats of the car
  it gets, which crashes the game (seen in game). A mod may also add patrols of its own, which a table
  of the game's ghost ids misses (seen in data). See
  [From ghost to crew and back](../engine-internals/ai.md#from-ghost-to-crew-and-back).
- **A refused patrol asks again every frame.** A ghost patrol the engine, or a mod, does not let out
  asks again on each frame until it is, so whatever answers it runs that often (read from code).
- **A crew of the other army fights everyone it passes.** A `Red_Faction` soldier is in the army
  opposite the map's wherever he is, so a patrol crewed with them fights mission camps and convoys of
  the map's army as well as guard posts (read from code). See
  [Who fights whom](../engine-internals/ai.md#who-fights-whom).
- **A soldier in the Grey army** is in the player's army, the one the Buddy Betrayal mission turns on
  him: while it runs, the engine's betrayal tests apply to every Grey soldier, a mod's included (read
  from code).
- **A vehicle follows its crew's threat.** A vehicle's brain takes its plan from what its crew counts
  as an enemy, armed or not: a patrol car crewed with unarmed civilians, who are of another army than
  the player, left its road and drove at him (seen in game). A civilian a mod puts in a patrol car is
  saved with the car, so a save loaded without the mod has nothing telling the brain he is peaceful.
  See [From ghost to crew and back](../engine-internals/ai.md#from-ghost-to-crew-and-back).
- **A hook on an engine test answers for everyone.** A test of two armies runs for every pair of
  pawns: buddies, Reuben, the Jackal and a story mission's soldiers as well as the mod's own. The
  mission-mode tests beside it, the Buddy Betrayal's mode 4 among them, are skipped for a pair the hook
  answers (read from code). See [Who fights whom](../engine-internals/ai.md#who-fights-whom).
- **A target or an attacker that is no pawn.** `IsTargetFriendly` counts a target that is no pawn
  agent, a vehicle, as the Grey army, and friendly fire asks the attacking entity's AI object, which
  for a grenade, a rocket or a car is not the player's (read from code).
- **A post's guards in a mission's layer.** Some of a guard post's soldiers sit in a layer that is on
  by default and switched off while one mission runs (`_disableformission\*`, `convoy_0N_disable`,
  `*_hide`), so the post has fewer guards, or none, for that mission (seen in data). See
  [Objectives and map markers](../engine-internals/campaign.md#objectives-and-map-markers).
- **A mission's own patrols.** Mission layers place patrol ghosts of the road patrols' archetypes
  (`GhostPatrols.Patrols.*` in `convoy_0N_disable`, `a2sm06_bargesequence_boat`,
  `a1lm01\misnbase_patrol_hide`), so an edit made for the road patrols reaches those missions'
  patrols too (seen in data).
- **A living soldier out of the world.** A soldier is unloaded with the sector he stands in, so a guard
  who walked across a sector border leaves the world alive while the rest of his post stays, and he
  stays out until his own sector has unloaded and loaded again. A rule that waits for every soldier of
  a group to die never ends for him (seen in game). See
  [Garrisons and patrols](../engine-internals/ai.md#garrisons-and-patrols).
- **Random encounters and roadblocks.** The random-encounter graphs pick an encounter at random when a
  proximity trigger fires and switch its mission layer on, so what spawns differs from run to run (read
  from code).
- **Reputation late in the game.** Each soldier compares the player's reputation with his own infamy,
  so the same soldier acts differently as the reputation grows (read from code). See
  [AI](../engine-internals/ai.md).

## Wildlife

- **An animal facing away**, a herd, a troop: path following avoids the player, and a troop flees as
  one. See [Animals](../engine-internals/animals.md).
- **Placed or spawned**: a placed animal starts its behaviour at load; one whose archetype a world's
  library lacks hangs the game on a teleport.
- **Each species dies its own way**: ragdoll, a clip then limp, or frozen.
- **World 1 and world 2** have their own spawners and biomes.

## Sky, light, weather and time

- **A mission's scripted fog or storm**: the escape from Pala, Hornet's Nest, sandstorms, the defoliant
  plane, and the final battle's storm factor. Missions set fog, light and storm themselves, past the
  weather and time of day, and the engine blends a scripted storm only into its own light and fog.
- **The hour against the sun's height**: dawn, dusk, the hours around midnight, and full night, where
  the engine's own night dome takes over. See [Time of day and lighting](../engine-internals/time-of-day-and-lighting.md).
- **Indoors and caves.** A screen pass sees an interior the same as the open air, and so does anything
  keyed to the sun's height: a cave at noon counts as full day.
- **The world's edge**, where painted land fills the horizon.
- **Zone weather**: the desert and the jungle blend weather apart.
- **Graphics options below high**: cloud shadows need the depth pass at high.
- **Zoom and the gun in frame.** A screen effect sized for the plain view is wrong through a scope,
  and the first-person gun is nearer than anything else.
- **Trees near an added light.** A scene light a mod adds lights a whole RealTree evenly once its
  cone touches the tree's bounds, so a coloured or narrow light tints trees beside where it falls. The
  engine's unload and saves know nothing of such a light, so the mod removes it at a load, in a
  vehicle and on a mounted gun itself.
  See [Entity instancing](../engine-internals/entity-instancing.md).
- **A new game's first day** opens on a fixed sky.
- **The clock run fast.** A bed's sleep, a mod's own skip and DevTools' time-scale setting all raise
  the day clock's time scale above the normal 6, so a rule keyed on the scale reaches all three; and
  hours of weather, AI duty sets and time-of-day triggers pass in seconds while the world runs at its
  normal speed (read from code). See
  [Sleeping runs the clock fast](../engine-internals/time-of-day-and-lighting.md#sleeping-runs-the-clock-fast).

## Sound

- **A weapon's layers**: first person, NPC, echo, crack and tail are each their own sound.
- **Banks** in the old IMA-ADPCM layout are misread, and a bank plays nothing until something asks for
  it to be loaded. A plugin that asks once, holding the bank by its own reference, plays it in the
  other world and after a load only if that reference keeps it loaded there. See
  [Audio runtime](../engine-internals/audio-runtime.md).
- **Openings feed two things**: a building's door and window ranges set both its muffling and how much
  outdoor echo reaches inside.
- **The player's own sounds** are world sounds, heard through the same occlusion indoors.
- **Sound regions**: a cell's region and intensity set the outdoor echo length, the reverb and the
  ambience's random one-shots together. Retail leaves the grid empty off the playable square, also on
  the navmesh block where the two maps meet, so an edit for that ground is heard only there, never on
  the test range. See [`.srl`](../file-formats/srl-zsr.md).
- **Audio backends**: a replaced `dsound.dll`, headphones with HRTF, OpenAL Soft's limiter.
- **Only the pause menu stops the game clock.** A sound a mod plays from a per-frame hook, timed on the
  game clock, plays on through a phone call, a scripted scene and the opening taxi ride (read from
  code). One timed on the wall clock runs on through the pause as well, and one still waiting at a
  load or a sleep plays after it.

## Drawing

- **A shared engine buffer**, such as the depth buffer, read by another mod: a change of its format
  breaks the other reader, and what one mod writes into it, every later pass reads: another mod's, the
  engine's own and an injector's shaders.
- **A device reset** frees `D3DPOOL_DEFAULT` resources. What the device refused is asked for again after
  it, so a feature that tells another mod what it cannot draw changes its answer at each reset.
- **Direct3D 10**, picked in the display options: no plugin's Direct3D 9 hook ever runs, so what a plugin
  switches off in the engine to draw itself is then drawn by nobody.
- **A gun whose clips miss its root bone**, such as the gold AK-47: node 0 stays at the origin, and what is
  placed from it lands off the gun.
- **Foliage in rays and camera booms**: leaves and swaying trunks come in and out of a ray's reach.
- **What crosses a ray's reach for a moment** and is gone: whatever the ray moved has to come back
  once the ray finds nothing, however little it moved.
- **The player camera's field of view** at `+0x108`, changed after the engine works it out: the
  scene camera takes it that frame, so every pass drawn from it does too, the sky, grass and lens
  flare among them, and so does what another mod draws from the camera (a scope's second view, a
  picture over the frame placed by projection).
- **Something worn or held by the player in first person**: the arms and the gun are drawn in the
  near depth range, in front of the world, so an entity bound to the body is hidden behind the arm
  unless its graphic component takes the player's near viewports and cast-shadow state, and gives
  them back in a view from outside ([the two models](../engine-internals/first-person-aiming.md#the-two-models)).

## Menus and the map

- **The pause menu's pages** fill their own fields; a page a mod changes shows pop-in or empty fields.
  The menu adds a Predecessor Files button when bonus content is unlocked, so a mod that lays out its
  buttons meets one more.
- **The map in a vehicle**: the view tips with the car, and the vehicle banks hold no map clip.
- **A map marker's icon per state.** A marker archetype names one icon for each state the mission
  scripts set (`archMapEnabled` for Enable, `archMapAvailable` for Available), so a change to one icon
  reaches every script that puts any marker of that archetype in that state, in both worlds: a giver
  shown only while a job waits is also hidden wherever a script enables it as a place to go (read from
  data). See [Objectives and map markers](../engine-internals/campaign.md#objectives-and-map-markers).
- **The banner at the top of the screen** shows one message at a time from a queue the mission
  scripts' `Objective Popup` boxes fill too, so a plugin's message can wait behind a mission's, or hold
  one back for its seconds (read from code). See
  [Objectives and map markers](../engine-internals/campaign.md#objectives-and-map-markers).
- **Quitting** crashes in the stock game, and the crash is logged on every quit without UFCP.
- **A HUD element a plugin shows or hides** goes back to its authored state when the HUD's package is
  made again, on a load or a quit to the menu, possibly at the same address, so a plugin that set it
  once sets it again after every load ([Magma patterns](../magma-ui/patterns.md#another-form-of-a-stock-image)).
- **The HUD's tried-reload byte** acts on the HUD's next update whenever it is set, so a plugin that sets
  it outside the HUD's own condition for R (in a cinematic, with the HUD off) brings the panels up later,
  where R would not ([What R shows](../magma-ui/engine-interop.md#what-r-shows)).

## Mission scripts

A mission acts and waits only through its script nodes, so a change reaches a mission through what a
node does, waits for or leaves set: [What a mission script can do](../engine-internals/domino-capabilities.md)
has each with the engine code behind it (RE-verified). A wait whose event no longer comes softlocks
the mission. By the kind of change:

- **Vehicle physics, engine and driving.** A convoy reports success or failure only through
  `CConvoyMission`, and the taxi ride's car and the characters' paths finish only when the follower
  reaches the path's end ([vehicles](../engine-internals/domino-capabilities.md#a-vehicle-convoy-or-path)).
  `VehicleDamage` waits for a state change `CVehicleTypeEngine::SetEngineState` sends, and scripts set
  cars unusable, indestructible or with a broken engine.
- **Player weapons, aim and inventory.** Scripts strip, give, draw, holster and select weapons, put the
  gun in safe mode, and wait for `CPickup::Pick` on mission items
  ([weapons](../engine-internals/domino-capabilities.md#player-weapons-and-inventory)).
- **Player camera, view and body.** Scripts switch to a cinematic camera, limit the turn, anchor the
  player to an animation in 23 graphs and teleport them; `LookAtTrigger` waits for where the player
  looks ([view](../engine-internals/domino-capabilities.md#player-view-controls-and-hud)). Placed
  cameras carry a field of view of their own (`A3SM15_EndCineCam` 60, the benchmark camera 50), which
  a change to the camera's field of view reaches too.
- **Controls.** Scripts push their own action maps, a tutorial box waits for a key, and
  `InputListener` waits for movement input.
- **Player health, damage and death.** `HealthEvents` waits for `Die`, counter events and threshold
  crossings in 41 graphs; scripts set scripted death and invincible pawns, and wait for the player's
  death and malaria blackouts ([health](../engine-internals/domino-capabilities.md#health-death-and-destruction)).
  Scripts also hurt the player by a set amount: Defence Reversal's `SendPierceStim` kills him with two
  capped hits of 1,604 when he leaves the church, so a mod that scales his health, or every hit on him,
  decides whether a scripted death still comes. A script's stim names no `sDetail`, a gun's names
  `BulletImpact` ([stims](../engine-internals/stims-and-damage.md#the-player)), and so do a mounted
  gun's and a launcher's, a flare's or a crossbow bolt's direct hit, the last four at level 0 to 2.
- **AI movement, perception and combat.** Every order a script gives a character (move, animate, bark,
  smart-terrain action, special combat, shoot, defend) and every check it asks for (radius, field of
  view, under attack) comes back as an event the character's brain sends: `specialcharacter`,
  `buddyworkspace`, `playerbrain` or `mercbrain`. A brain edit or a change to how characters move, see
  or fight reaches them ([orders](../engine-internals/domino-capabilities.md#a-character-finishing-an-order),
  [checks](../engine-internals/domino-capabilities.md#a-characters-check-of-the-player-or-the-fight)),
  and scripts hold social regions, scripted AI mode and navmesh volumes. Which brain subtree answers each
  order, and the task classes it runs, is in
  [What the brains answer](../engine-internals/domino-capabilities.md#what-the-brains-answer).
- **Wildlife.** The opening's animal follows a scripted path and reports its end like a vehicle.
- **Sky, weather and time.** Scripts set the time of day and override fog, cloud, wind, lighting, bloom,
  depth of field and storms; `Delay` counts the game clock in 123 graphs
  ([held state](../engine-internals/domino-capabilities.md#state-a-script-leaves-set)).
- **Sound.** 111 graphs wait for a mission's bark bank to load, `PlayBark` waits for the brain to
  finish the line, and a phone call waits for its voice to end; scripts hold a sound mix and the
  music's state ([other waits](../engine-internals/domino-capabilities.md#waits-that-are-not-engine-events)).
- **HUD, map and menus.** Scripts switch the HUD to cinematic mode, push objectives, change map
  markers, replace the map texture and wait for the player's answer to message boxes.
- **Using things.** `ProximityTrigger` waits for `Enter`, `Leave` and `Use` from
  `CProximityTriggerComponent` in 106 graphs, the most used wait; doors, usable objects and
  `PawnInteraction` wait for their own use ([the player acting](../engine-internals/domino-capabilities.md#the-player-acting)).
- **World objects and archetypes.** Missions name 1,856 placed objects by entity id: triggers, sounds,
  doors, characters, convoys. A layer that moves, removes, renames or rebuilds one, or changes a named
  character's archetype, leaves a node acting on nothing or waiting forever
  ([world objects](../engine-internals/domino-capabilities.md#world-objects-a-mission-names)). 23 nodes
  wait for an entity to spawn, and a destructible's state changes and destruction are events missions
  count.
