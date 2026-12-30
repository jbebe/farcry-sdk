# DevTools

The developer side of Far Cry 2, made reachable.

DevTools is an [FCSE](../../tools/FCSE) plugin for people working on the game rather than playing
it. Like [UFCP](../UFCP) it patches `Dunia.dll` in memory at startup, so it overwrites nothing,
leaves no trace when uninstalled, and stacks with whatever else is installed. The two are separate
plugins because they are for different people: UFCP is what a player installs, this is what a modder
or a reverse engineer installs, and either can be dropped into `bin\plugins\` without the other.

## Fixes

Applied unconditionally, with no setting.

- **Savegame launch** — `-load <name>.sav` quit to desktop in a fraction of a second instead of
  booting straight into the save. The command line's own way to skip the menus, unusable as shipped,
  and the difference between testing a change in seconds and clicking through them every time.
- **Skip intro** — the Ubisoft, Dunia and rating movies no longer play on every launch. The splash
  page's own `SkipIntroMovies` path is taken unconditionally; the profile flag is left alone.
- **Skip title screen** — the menu appears without waiting behind "press any key". The main menu's
  initial state falls straight through into the next.
- **Multiple instances** — a second copy of the game starts while one is running, instead of
  refusing. `InitDuniaEngine` still looks for the `FarCry2Instance` mutex, but never acts on it. Two
  games started from the same install share `bin\fcse.log`, which only the first can write, and the
  remote control's pipe, which only the first serves; games from different installs share neither.

## Options

One row each in the Mod Configuration Menu, saved under `[DevTools]` in `bin\fcse.ini`. FCSE owns
the stored value, so whatever you set survives a relaunch.

**Five are on out of the box** — the developer console, the FPS readout, the startup skip, fast
loading and the free camera on `F2` — because they are what the plugin is installed for.
**Everything that changes how the game plays is off**: god mode, infinite ammo, unlocked weapons and
diamonds. So installing DevTools opens the game up without altering a playthrough until you ask it to.

**Developer console**, off by default, lifts the `ConsoleDeveloperOnly` filter from Far Cry 2's own
console, which opens on `~` whether DevTools is installed or not. About 57 commands — `load_level`, `set_health`,
`teleport_to_current_objective`, `aidebugtool`, `console_dump_elements` and the rest — are hidden
from the `?` listing and from command lookup alike, so typing one answers "Unknown command"; with
this on they are listed and they run. Only the developer test is lifted: the context mask that keeps
multiplayer-only and editor-only commands out of a single-player console still applies. Note that
none of this is needed to *script* the game — a `#` prefix already runs arbitrary Lua past every
filter — so this is about making the built-in commands reachable by name. See
[the developer console](../../docs/docs/engine-internals/developer-console.md).

**Invincibility**, off by default, is three things rather than one. The `cheat_GodMode` profile flag,
re-applied every frame because a profile reload puts the file's value back. A health floor, because
that flag stops damage but never lifts a player who is already hurt back above the health-failure
threshold — the floor tops the counter back up through the engine's own `SetToMax`, and leaves alone
the three states that park the player below the threshold on purpose, so a scripted failure and a
buddy rescue still play out. And vehicles, which the flag reaches not at all: both damage entry
points on the physics component are hooked, for the vehicle the player is actually in. Drowning and
scripted destruction stay lethal.

**Infinite ammo**, off by default, sets the `cheat_UnlimitedAmmo` profile flag — and then puts the
syringe back. Magazines and consumables come out of one shared decrementer that returns early while
that flag is set, so unlimited ammo silently makes healing free and removes the malaria economy the
campaign is built on. The three call sites that spend a syringe are identified by their return
address and the flag is cleared around that one call. This corrects the `cheat_UnlimitedAmmo`
catalog row too, which reaches the same flag by a different road.

**Unlock all weapons**, off by default. The `cheat_AllWeaponsUnlock` flag bypasses the per-weapon
unlock list, which is why its catalog row can only promise the weapons the current map offers; the
two act-tag comparisons in `CWeaponBazaar::IsWeaponUnlocked` are what actually hold the rest back.
Both are patched while this is on, so the bazaar stocks every act.

**Diamonds**, `0` by default, is a target rather than a gift. `Cheat_AddDiamonds` adds a number and
that is the end of it — the diamonds are real, they go into the next save, and a test run funded that
way has rewritten the profile it ran on. This tops the wallet up to the setting every frame and
remembers the shortfall as a grant: spending comes off the grant first, lowering the setting hands
back only what is above it, and a save is written with the grant subtracted out. Set it to zero and
the grant is handed back.

**Noclip key** and **Freecam key**, both `Off` by default, are two ways to leave the ground, and only
one can be up at a time. Neither is reachable from the console — see
[the free camera and noclip](../../docs/docs/engine-internals/free-camera-and-noclip.md).

**FPS counter**, off by default, writes the global behind the `showFps` console variable directly.
The catalog row does the same thing, but does not survive a restart and cannot be used before the
console registers the variable; this is delivered at load, so the readout is up for the loading
screen too.

**AI view**, off by default, draws what each soldier near you sees of you, as lines in the world
itself. They are drawn at the end of the world's own render, against its depth and through its
camera, so walls hide them; Present is too late, because the scene's depth is gone by then. Lines
are strips three pixels wide that turn to face the camera. For each soldier:

- his focus cone as his archetype sets it, in cyan, and the wider cone the engine tested this
  update, in blue, as translucent sectors on the ground at his feet (with the Combat Overhaul,
  the wider one spans 180°);
- a white line where his head points;
- a line to your head and a bar above his, coloured by how visible you are to him against his own
  thresholds, which his state sets: grey below the point where he senses something, yellow from it,
  red from the point where he sees you as an enemy. The bar is a metre tall at full visibility, with
  ticks at his two thresholds and at 1;
- a magenta cross where he last perceived you, joined to him while he cannot see you plainly.

The data is copied out of each soldier's vision update (`CSensorySystem::AddTargetDataToKB`), so a
soldier appears once he first considers you and disappears a second after his updates stop.

**Bullet impacts**, off by default, draws a dot in the world at every bullet hit, for four seconds of
game time, so the dots stay while P holds the clock. Yours are red; everyone else's are blue: soldiers',
mounted guns' that soldiers operate, and the ambient random shooters'. Each dot is seven pixels across
at any distance, and is drawn over the finished frame in exact red and blue, over the HUD and your own
gun too, so no dust, smoke or bullet hole covers it. A dot is hidden when something stands more than
0.1 m in front of its hit, judged a frame or two late. The Armory tab's checkbox sets it for the
session; `fcse.ini` keeps its value. The dots come from the engine's own bullet puffs
(`CWeaponFireBulletProperties::SpawnBulletPuff`), so none appears where the engine spawns no puff: a
soldier's bullet that hits a comrade (friendly fire) and every later hit of that bullet, and a second
hit in a row on the same body.

**Skip system detection**, off by default, cuts the hardware probe out of startup. `systemdetection.dll`
spins up WMI to enumerate the hardware and DxDiag to enumerate the display before the menu appears,
and both are worth seconds on every launch. WMI is refused outright and DxDiag is proxied and cached,
by redirecting one import in that one module. **This is the only option here that can crash on some
machines**, which is why it is in DevTools rather than UFCP: seconds off a hundred relaunches is
worth a risk no player should be asked to take.

The probe runs once and early, before the menu, so switching this on has no effect on the launch you
are in — it is saved and applies to the next one. The log says as much.

**Fast loading**, on by default, takes out the waits a save load spends doing nothing. None of them
changes what loads; they only stop the game waiting for things a single-player reload never needs:

- **The request thread** stops sleeping between passes while a loading screen is up, so the files
  arrive as fast as the disk can serve them. It keeps one core busy while loading, so it applies only
  with four or more processors.
- **Shaders** are created 1,000 a loading-screen frame instead of 10.
- **The renderer's second camera pass** is skipped, because the shaders it waits for are already made.
- **Deleting the session** no longer lingers a second for clients an offline session never has.
- **Continue** no longer waits 1.5 s after the save is read.
- **An unplugged gamepad** is asked whether it is there every two seconds instead of on every poll,
  each of which costs a device enumeration.

Each part finds its own site and is left as shipped if it cannot; the log says which. See
[loading a save](../../docs/docs/engine-internals/loading-a-save.md) for what each wait is.

## Camera modes

Two ways to fly, bound from the Mod Configuration Menu and off until you bind them, and a pause on
`P`. Only one can be up at a time, and picking a key the other mode already holds leaves the one you
just set unbound — one key toggling between both would leave no way back to the game. The log says
when that happens.

**Noclip** detaches the player: physics off, so no collision and no gravity, and the body flown
directly. The view stays on the head, so it is still the player's camera and the HUD is still up,
which is what makes it useful for walking a level rather than photographing one. The pause menu,
quicksave and quickload are refused while it is up — saving a position the player could not have
reached ends badly.

**Freecam** leaves the player standing and detaches only the view, which is the one to use when the
thing you want to look at is the player, or a firefight that has to keep happening while you watch.
It activates a free camera the shipped game still carries and never uses. That camera is
entity-library data rather than code, so a heavily modded data set can simply not have it; if so the
log says as much.

| | |
|---|---|
| `W` `A` `S` `D` | move |
| `Space` / `Left Ctrl` | up / down |
| mouse | steer |
| arrow keys | steer, freecam only |
| `Left Shift` / `Left Alt` | cycle speed up / down, ten steps, wrapping back to normal |

Noclip's speed tops out lower than the free camera's, because the world still has to stream in
around a body that is really there.

**Pause** is `P`, always, with no binding to set. It stops the game clock, so physics, AI,
animation and game time stand still, and puts up the free camera with the keys above, flying through
the frozen world. `P` again puts the view back on the player and the clock back to its pace. The
pause menu, quicksave and quickload are refused while it is up, as with noclip.

## These and the `cheat_*` commands

Five of the options above overlap a row in the command catalog — `cheat_GodMode`,
`cheat_UnlimitedAmmo`, `cheat_AllWeaponsUnlock`, `Cheat_AddDiamonds` and `showFps`. The rows stay,
because they are the game's own commands and cost nothing to keep, but each option above does
strictly more than the row it overlaps, and the reasons are in each entry. If you want the shipped
behaviour, the row is still there.

## Command API

Far Cry 2's console, callable from code. `src/engine/console.h` runs a line exactly as typing it
would — `#` Lua escape included — and raises the developer flag for the duration, so a
developer-only command runs whether or not the option above is on. `src/engine/game_thread.h` is
the frame the work runs on: a line posted from anywhere is copied and executed at the end of the
next one, on the thread the engine updates from.

`src/commands/catalog.h` is the same thing as data. 277 commands, each with a category, what kind of
argument it takes and what to call it, so whatever drives them enumerates the table instead of
hard-coding names. 89 are described by hand, down to the values a cheat or a draw method accepts;
the other 188 are Far Cry 2's own config settings, listed straight out of
`ConsoleElementsDump.txt` and uniform enough to need nothing said about them.

Only commands that still do something are in it. The engine registers 416 names, and a good number
reach a handler that reads its arguments and returns, or set a value nothing looks at —
`load_level`, `aidebugtool`, `runtests`, `SetMaxFrameRate` and the whole `set_weather` family among
them. Which ones, and how each verdict was reached, is in
[the developer console](../../docs/docs/engine-internals/developer-console.md).

**Nothing here is a setting.** No row in the Mod Configuration Menu and no key in `bin\fcse.ini`.

## Overlay

**Home** opens it, in game or in a menu. The command catalog on screen, split by category — `All`,
`Cheats`, `Player`, `Camera` and the rest — with an argument box or a pair of buttons depending on
what each command takes, and a note on hover for the ones with something to warn about. Running a
command queues it for the engine's next frame, so the click and the command are never on the same
thread as each other.

There are more pages than fit across the window, so only the ones you pin stay as tabs: Armory,
Spawner, Range, Lua, Diagnostics and Weather to begin with. **More**, at the row's end, lists every
page. Click a name to open it, or tick its box to pin or hide it. A page you open without pinning gets
a tab of its own until you move to another. The pins are saved in `bin\DevTools-config.ini`, because
FCSE's own settings can only be changed from the Mod Configuration Menu, with every page there was at
the time, so a page added in a later version starts pinned or not as it would on a new install.

The Environment tab puts the clock and the weather above its commands. Storm, rain and wind each
offer Engine, Off, and a way to force them: a storm strength, rain on, a wind speed and direction.
Forced rain falls under a clear sky. Under each is what the engine is doing with it right now: the
storm's curve and override, the cloud cover rain is rolled against and when it rolls next, the wind's
force and direction. The forces are written into the environment manager on every engine frame
rather than sent as console lines, and nothing is saved: each launch starts with the engine's own
weather.

The Weather tab is Sky Overhaul's weather, and says it needs Sky Overhaul without it. A button for
each of its weathers, a line of them per family, holds that one in place of the timeline, and
**Timeline** lets it run again; the one in force is lit. Below them, buttons put a storm cell overhead
or 6 km upwind to drift over, or take it away, and under those is the weather overhead, what it is
turning into and when, and how near its storm cells are. Storm, rain and wind forced on the
Environment tab still win.

Other plugins can add windows of their own. Each time Home opens the overlay, the open windows are
laid out side by side — DevTools' first, then the rest in the order they were added — and after that
each can be dragged anywhere. A window's close button closes only that window, and it stays closed
until the game restarts: the bar across the top lists every closed window, and a click opens it
again.

The options above are not here: they live in the Mod Configuration Menu because that is what saves
them. FCSE owns a setting's stored value and offers no way to write one back, so a switch in the
overlay could change the running game but never the file.

While it is open the game cannot see your mouse or keyboard, so clicking a button does not also fire
your weapon. Press Home again, or close the last open window, and input goes straight back.

It draws with [Dear ImGui](https://github.com/ocornut/imgui), fetched at configure time and compiled
into the plugin. It draws just before the engine's `Present` calls Direct3D's, lets go of its buffers
when the engine's `Reset` runs, and binds the back buffer explicitly for the draw, so it works under a
wrapper such as dgVoodoo too. Far Cry 2 ends a scene several times a frame and holds the mouse
through DirectInput, and both of those shape the result — see
[presenting a frame](../../docs/docs/engine-internals/presentation-and-input.md).

### Diagnostics

The Diagnostics tab is always live. It shows what the game costs to run right now,
beside a baseline this rig measured running the game as it shipped, so a mod's cost reads as a
change from that baseline.

- **Frames.** Frame time and GPU time per frame, plotted over the last 512 frames, with a hint
  saying whether the frame is waiting on the GPU or on the engine thread. GPU time comes from
  Direct3D timestamp queries. While the CPU is the bottleneck it includes the time the GPU spent
  waiting for commands, so it only equals the GPU's cost when the GPU is the bottleneck.
- **Address space.** How much of the 4 GB is in use (2 GB without large-address-aware), and the
  largest free block, with the worst of each since launch. Far Cry 2 is a 32-bit process, and it
  fails an allocation when no free block is big enough, even while plenty is free in total. So the
  largest free block turns amber below 256 MB and red below 128 MB.
- **The table.** Each measure now, the baseline's value and the change, coloured where it moved more
  than 5%. The measures are:
  - frame time and frame rate, averaged and at the slowest 1%, over the last 512 frames
  - GPU time, averaged and at the slowest 1%, over the same frames
  - GPU usage and VRAM, the figures Task Manager shows for the process, when Windows provides them
  - how busy the engine thread keeps one core, and the process's share of all cores
  - committed memory, private bytes and the largest free block

The measurements run on a thread of their own once a second, or cost next to nothing per frame.
They run whether the overlay is open or not.

**The baseline** is measured by the game's own benchmark, once per rig. Launch through FCSE with only
`DevTools.dll` in `bin\plugins\`, vsync off, and `-benchmark`, for example:

```
-benchmark path -world world1 -benchmarkinputname "Benchmark_Small" -benchmarkloop 1
-RenderProfile_VSync 0
```

DevTools measures only while the benchmark counts frames: from the end of its warm-up to the report
it writes at the end of each loop, across every loop. Memory is kept as the worst of the run, and
everything else as its average. At each report the run is saved to `bin\DevTools-baseline.ini`,
because the game quits after the last loop, and is written to `fcse.log` as one line. Every benchmark
run replaces the baseline.

The baseline records the GPU, CPU, resolution and plugins it was measured with. The tab warns when
the GPU or CPU differ from this rig's, when the resolution differs, and when vsync was on for either.

### Lua

The Lua tab runs a line of Lua in the game's own script state and shows what
Lua reports back. **Run** executes the line as a chunk. **Evaluate** reads it as an expression and
prints its value as `tostring` renders it, so a script's global or `GetLocalPlayerId()` can be
inspected without a visible side effect. Both run at the end of the next frame.

The retail build drops script errors and `System:Log` lines. Both are caught here instead, with the
failing function, file and line for an error, and are written to `fcse.log` as well, so they survive
a crash that follows them.

### Spawner

The Spawner tab puts things into the world in front of you: vehicles and soldiers. The
vehicles are every land vehicle, boat and the hang glider, the DLC's ATV and Unimog, and the Rover, both boats
and the Unimog once per mounted gun. A click spawns one 8 m ahead at the end of the next frame, facing the way you face, and drops
it from 1.5 m above your feet, because the game's spawn call does not find the ground. Hovering a
button shows the archetype it spawns.

Soldiers come as a squad: **Squad size** sets how many, 1 to 6, and a click stands them side by side
25 m ahead, a step apart, facing you. There are both factions, each class as a Caucasian and a
Nubian, and six of Ubisoft's own test soldiers (`enemy_archetypes.MercTest`). Only the test range,
the [test range](#test-range), has every one of them. The campaign worlds' libraries
lack some, and clicking one of those logs a Lua error.

A spawn is a call to `SpawnEntityFromArchetype`, the Lua global the game's own scripts use, and the
line it runs lands in the Lua tab along with any error. In a menu there is no one to spawn in front
of, so nothing happens and `fcse.log` says so.

### Test range

DevTools carries a world to fight in while working on the combat mods: `testrange`, `tmpla`'s flat
512 m plain with a hub of cover walls in the middle and an arena for each kind of fight around it.
Nothing else is in it, so whatever happens there comes from what is spawned into it. It is built the
way any new world is ([Make a new world](../../docs/jackall/world/new-worlds.md)):

- `range\content\` holds the walls, as the fragments JackAll's map editor saves, and the two
  archetypes only the range names, as library fragments. The walls are copies of two retail
  instances:
  - `CoverObjects.WallBarrier01_BK.Multi_0` from `mp_16_airbase`, a barrier 1.3 m high and 1.55 m
    deep that slopes to its top, 2.25 m along it: the cover of every arena, end to end in rows;
  - `CoverObjects.WallEroded10_BK.Multi_0` from `mp_07_m_dogon`, a 6 m concrete wall up to 1.4 m
    high with a broken top, only in the hub: through its gaps a crouched player is half seen.

  It also holds `vegetation.xml`, the [vegetation plan](../../docs/jackall/world/new-worlds.md#vegetation)
  for the grass field north of the hub: x 192 to 320 and y 320 to 384, world 1's tall savannah
  grass `1_grasssavannah_b`, one of the few meshes that hide a crouched player from soldiers. West of
  it, at x 128 to 192, is a grove of small acacias about 14 m apart with ziziphus bushes between
  them. The navmesh is cut around the acacias' trunks; not yet seen in game.

  West of the hub is a tree garden: one of each main species along x 70,
  16 m apart from y 150 north: big acacia, acacia, savannah fig, camphor, baobab, jackalberry, large
  tamarix, euphorbia, saguaro, aloe, palm, banana, jungle fig and, at y 370, a kapok.

  `terrain.xml`, the [terrain plan](../../docs/jackall/world/new-worlds.md#terrain), raises a crest
  1 m high and 12 m wide along the field's north edge, y 376 from x 272 to 352. It is grassed as far
  as the field's east end at x 320 and bare past it. A soldier's line over it to a standing player
  clears the ground by about 0.7 m, so only the grass on top hides him. On the bare part's top, at
  (340, 376), stands one `rt_bush_tamarix_small`, 2.4 m wide and 2.7 m tall.

  Three patrol routes, each an AI path, a `CBasicShapeEntity` of points 5 m apart, and an
  `STP_archetypes.Duty.Patrol` point at its start that names it: south of the hub along y 110 from
  x 140 east to 340; through the grass field along y 352 from x 318 west to 203; and along x 100 from
  y 125 south to 55, up to the low wall. A soldier spawned at a point walks its path, facing mostly
  along it, but only after about 50 s of the idle wandering a soldier with nothing to do starts with
  (fc2drive, 2026-11-03). A point two sectors from the player was never taken up, read as its sector
  not loaded; the wall route's start was moved next to the player's sector for it.

  The guard post's four guards stand on four `WallBarrier01_BK.Multi` copies (ids ...490 to ...493)
  buried under them, their tops 0.39 m below the ground. A soldier placed in a sector that loads far
  from the player died of a Crush stim of 1000 about a second after he spawned, as a soldier who
  starts to fall and finds no ground within 10 m does ([stims and
  damage](../../docs/docs/engine-internals/stims-and-damage.md)): in each of 17 far respawns
  at most two of the four lived, 5 of 68 guards (fc2drive, 2026-12-05, GOG). With the barriers the four lived through 12 of 12
  respawns, hostile and friendly, though in 3 of the 12 up to three of them stood 0.5 m low, on the
  barrier and under the ground.

  East of the hub, beside the guard post, is a road-patrol route: a closed loop of 58 points 14 to
  20 m apart on the flat ground, 889 m round, a `CBasicShapeEntity` in the range's `mapsdata`
  (`content\mapsdata\`, id 2099100000000000510). It runs along y 190 from x 368 to 492, 30 m north
  of the post, and back along two 28 m notches 110 m deep down from y 335 to y 225, so most of it is
  more than 128 m from a player at the post. Two retail ghost patrols follow it, placed in the same
  `mapsdata` the way retail places them, 104 m apart across the loop: a
  `GhostPatrols.Patrols.JeepWrangler` (id ...511) at (492, 325) and a
  `GhostPatrols.Patrols.Rover.M249_Mounted` (id ...512) at (392, 295). They stay ghosts until the four
  sectors under them are loaded and the player is 128 m or more away (64 to 128 m behind him), then
  drive. Nothing is drawn or spawned for them; not yet seen in game.
- `range\build-layer.ps1` makes the world's files from the installed game's `tmpla` with
  `jackall-cli world new`, then packs them with the content into `layer\` with `jackall-cli world pack`.
  The layer is game files and is not committed. The guard post's marker, which `content\mapsdata\`
  holds, is added to the new world's `mapsdata` main layer there, since no archive provides that file
  for a fragment to merge onto. The range's entity library is a copy of retail
  `tmpla`'s, so a mod's `tmpla` fragments never reach it: a mod that changes archetypes there writes
  fragments for `worlds\testrange\generated\entitylibrary.fcb`, as Combat Overhaul's guns do.

```
.\mods\DevTools\range\build-layer.ps1
tools\JackAll\src\JackAll.Cli\bin\Release\net10.0\jackall-cli.exe mod build --game "C:\Games\Far Cry 2" --layer <installed layers> --layer mods\DevTools\layer
```

The **Range** tab has **Travel to the range**, the same as
`#GameChangeWorld("testrange", "2054037628277228842")`, and a button per scenario. A scenario covers
rows of the Combat Overhaul's [finish checklist](../../docs/docs/design/difficulty.md#finish-checklist).
Pressing it does the following, as one chunk of the game's own Lua:

1. Removes everything the last scenario spawned.
2. Sets the time to noon, so runs compare.
3. Moves you onto its arena's start, facing the enemy. Within 150 m of it you are placed there
   directly, the way noclip moves you: collision off, position and facing set, collision back on.
   From farther away, `TeleportEntity` takes you to a spawn point spawned there and copies its
   position and facing, behind a loading screen of about 17 s during which the soldiers spawned next
   already move, see and report.
4. Spawns its soldiers. Only the sniper is put on a post: a soldier spawned onto a guard post stood
   blind for about 7 s, facing the player 10 m away, while one spawned without a post engaged at
   once. Without a post a soldier moves sideways around the player once he fights.

Only one scenario's soldiers are ever alive, so the arenas do not disturb each other. Hovering a
button shows what to do and what to look for; the running scenario's steps stay in the tab. Toggle
invincibility yourself: it is on unless the scenario tests damage to you.

| Arena | Where | Scenarios | Rows |
|---|---|---|---|
| Duel lane | open ground east of (30, 110) | rifleman at 10, 20 and 50 m; rifleman side-on at 30 m; machine gunner at 20 m; two riflemen at 20 m; shotgunner at 10 and 40 m; rocket man at 40 m | 2 to 8, 16 to 18, 20 |
| Low wall | three barriers end to end at (100, 40), 6.75 m along their tops, the soldier 30 m north | rifleman over the low wall | 9 |
| Long wall | a wall at y 440 across the whole range, so the squad cannot go round it, an 18 m wall 20 m behind it, the squad 40 m south | squad at the long wall | 11, 13, 14, 15 |
| Suppression | two 18 m lines at x 420 and 460 | two riflemen behind cover | 12 |
| Sniper | a 12 m wall 3 m in front of (380, 370), the sniper at (440, 437), 90 m away: at 150 m the game removed him | sniper at 90 m | 9, 15 at range |
| Grass field | the player 20 m into the grass at (256, 340), facing north | riflemen at 20 m in the grass and at 50 m past its edge | 10 |
| Grass crest | the player on open ground at (316, 392), facing south over the crest | a rifleman 36 m off behind its grassy part, one behind its bare part, and one 30 m behind the bush on it | 24 |
| Guard post | a retail-shaped guard post at (416, 160): an ammo marker in `mapsdata`, four placed Blue faction soldiers within 8 m of it and four smart-terrain points (three `Duty.Guard`, one `Rest.Piss`); the player 20 m south at (416, 140), facing it | walk up to the post; nothing is spawned | none, for Outpost Overhaul |

Not covered yet: **pistols and SMGs in row 8**, since no soldier archetype carries one as its main
weapon. The navmesh lays cover points along every
wall (120 of them), so soldiers should take cover behind them. That is not yet seen in game.

`tmpla`'s south-west sector, x and y below 64, is flooded: it has a water plane at 32 m, 16 m above
the ground. Nothing is placed there.

### Armory

The Armory tab has a button for each of the 28 guns of the game's own
`CHEAT_GiveWeapons` box, the gold AK-47 and the DLC's three, under the class the gun is really carried in: the M1903
is a primary and the flare gun a secondary, whatever their archetype names say, and of the DLC's the
silenced shotgun is a primary, the sawed-off shotgun a secondary and the crossbow a special. Hovering
a button shows the archetype.

A click works like a pickup, at the end of the next frame: the gun of that class you carry drops at
your feet, and the new one is drawn at once, full and new. If you already carry that model, it is kept
and restored, so repeated clicks leave nothing on the ground. The result shows in the tab and in
`fcse.log`, as does the reason when a gun cannot be given.

**Buy all accessories**, above the gun buttons, marks Weapon Customization's eight arms-dealer
accessories bought in the current save without spending diamonds, skipping any already held; they stay
bought in that save. Without Weapon Customization the shop lists none, and the first refusal shows under
the button.

**Bullet impacts**, at the top of the tab, turns the option of that name on or off for the session: a
dot at every bullet hit, red for yours and blue for anyone else's.

Above the buttons are two controls for whichever gun is in your hands, however it got there. Both
follow the gun, so the slider falls as you fire:

- **Ammo** runs from 0 to what the gun holds in all: its magazine plus its spare pool, on the current
  difficulty and with upgrades. The magazine fills first and the rest go spare, as when a pickup shares
  out its rounds. Spare is one pool per ammo type, so it also changes every other gun of that type.
  The LPO-50 has no magazine or spare, only fuel. Ctrl+click types a number.
- **Health %** is the gun's reliability as a percentage of its maximum: 100 is new, 0 is worn out. It
  applies when you press Enter, click away or use the step buttons.

### Adding a window from another plugin

`include/devtools_api.h` is the contract, the way `fcse_api.h` is FCSE's, and says what DevTools does
with a window and what it refuses. A plugin adds one from its `FCSE_OnRegisterFunctions`, which runs
once every plugin has loaded:

```cpp
#include "devtools_api.h"

void DrawMyWindow(void*) { ImGui::TextUnformatted("Hello from my plugin"); }

extern "C" __declspec(dllexport) void FCSE_OnRegisterFunctions(const FCSE_PluginAPI*) {
    DevTools::Overlay::AddWindow("My plugin", 360.0f, 200.0f, &DrawMyWindow);
}
```

It calls `FCSE::Bind` in its `FCSE_Load`, which is what lets `AddWindow` log a failure, and builds its
own Dear ImGui by including `include/devtools_imgui.cmake` and linking `imgui`.
[Sky Overhaul](../sky-overhaul) is the working example.

`DevTools::Overlay::PostLine` runs a line in the game's console from the same plugin, as if typed:
`#` escapes to Lua, developer-only commands are reachable, and the line runs at the end of the next
frame, so a window can post one straight from its draw. Sky Overhaul's window sets the clock this way.

## Remote control

Launched with `-devtoolsremote`, DevTools serves a local named pipe, `\\.\pipe\DevToolsRemote-<folder>`
named after the install's folder (`DevToolsRemote-Far Cry 2`, `DevToolsRemote-2`), for a program to
drive the game. [fc2drive](../../tools/fc2drive) is the program. It is off otherwise, because
whatever connects can run any Lua in the game, and the pipe refuses connections from other machines.

Each command is one line, and each answer one line of JSON with `ok` true, or false and an `error`.
Commands that touch the game run at the end of a frame and answer after, so a `goto` answers once the
world there has loaded.

| Command | What it does |
|---|---|
| `state` | Whether the player is in a world, whether a loading screen is up or anything is streaming, and `ready` for none of those. Then position, yaw, the look's pitch, `crouched` and `in_vehicle`; the `camera` the frame is drawn from, its position, yaw, pitch, roll (right positive) and the horizontal field of view on this screen; the gun in hand, its rounds and health, and whether it is `jammed`; whether a recording is being made or played; and the game's window. Angles are degrees. While the engine is too busy loading to reach the end of a frame, only `ready` false and `busy` true |
| `goto x y z [yaw]` | The game's own teleport, then the facing in degrees, turned through the player's look, since a facing set on the body does not hold. Answers a frame later, once the body faces it |
| `look <yaw> <pitch>` | Points the player's look, in degrees: yaw as `goto` takes it, pitch up positive. Answers with the state a frame later |
| `action <signal> [values]` | Fires an action by its name in the action map, as the player's bindings would: `startshooting 1`, `stopshooting 0`, `move 1 0`, `look 0 -0.5`, `use 1` |
| `shot <path>` | Writes the next finished frame as a PNG, before the overlay draws on it |
| `lua <code>`, `eval <expression>`, `console <line>` | The Lua tab's Run and Evaluate, with the lines they added, and a console line |
| `guns`, `give <archetype>`, `rounds <n>`, `gunhealth <percent>` | The Armory's list and what its controls do |
| `buy <item>` | Marks one of the arms dealer's items bought by its `name` (`buy nato laser`), as a purchase records it and without spending diamonds, so it rides the next save. Fails for a name the shop does not list and for one already bought, and says so in the console |
| `buyaccessories` | The Armory's button: buys each of Weapon Customization's eight dealer items the save does not hold yet, answering ok or the first refusal (without Weapon Customization the shop lists none) |
| `spawnpickup <archetype>` | The Spawner's call for something to pick up, close to the player and low, facing 0: spawned turned the way the player faced, an AK-47 was not offered for use |
| `spawn <archetype> x y z [yaw]` | Spawns into the Range tab's `TestRange` table and answers with the entity's `id`. The spawn does not find the ground |
| `clear` | Removes everything `spawn` and the Range tab spawned |
| `entity <id>\|player [class]` | An entity's archetype `name`, `pos`, `yaw`, and `health` and `max_health` where it has them; with a component class such as `CPawn`, whether it `has` one of that class or a class derived from it |
| `sight` | Each soldier whose sight of the player updated in the last second: where he stands, `distance` to the player, whether he `known`s of him, the `visibility` and whether he is `plainly_seen`, as the AI view draws them. The first ask starts the copying, so it can come back empty |
| `impacts` | Each bullet hit still held while Bullet impacts is on, newest first: `pos`, `by` (`player` or `other`) and its `age` in game seconds; the list is empty with the option off |
| `setting [plugin] name = value` | Any mod's setting for this launch, spelled as in `fcse.ini`: `setting [DevTools] Infinite ammo = true`. Nothing is saved |
| `pause on`, `pause off` | Stops the game clock, so the world stands still while frames keep coming, or starts it again |
| `weather clear`, `weather engine` | No storm, rain or wind, or the engine's own |
| `skyweather <id>`, `skyweather timeline` | Holds one of Sky Overhaul's weathers by its id (`C5`, `S3`), or lets its timeline run; fails without Sky Overhaul |
| `skycell over`, `skycell ahead <m>`, `skycell upwind <m>`, `skycell <deg> <m>`, `skycell off` | Puts a Sky Overhaul storm cell overhead, ahead of the camera, upwind to drift over, or toward a heading given as the wind's; `off` takes it away; fails without Sky Overhaul |
| `send <channel> <text>` | Hands the text to every plugin listening on that FCSE channel, as another plugin's `Send` would; fails when nobody listens. Inventory Overhaul's test window hears `inventoryoverhaul`: `give <id>`, `fill` |
| `record`, `stoprecord <path>`, `play <path>` | See below |

Actions are not keypresses. They reach the listeners the bindings reach, so they ignore how controls
are rebound, and they work with another window focused. Real keys and the mouse still reach the game
as well.

**Recordings** keep every action the game acts on, the player's or a script's, as a text file with a
line per action: seconds from the start, the signal in hex, its values. Playing one fires them at those
times from wherever the player is now, inside a normal game, so start it from where it was recorded. A
replay ended 3 mm from where the recording did, over 3.5 s of walking and firing. AI and physics are
not recorded and will differ.

## Session log

Launched with `-perftest`, DevTools writes every frame presented to
`bin\DevTools-session-<date>-<time>.csv`, for comparing two sessions played the same way, one with
a mod and one without. Each launch with the switch starts a new file.
Three `#` lines head it: the date, the resolution, vsync, GPU and CPU, and the FCSE plugins loaded
from `bin\plugins\` and its subfolders. Then a row per frame:

| Column | |
|---|---|
| `t` | seconds since the file's first frame |
| `frame_ms`, `gpu_ms` | the frame's time and its GPU time, as the [Diagnostics](#diagnostics) tab measures them; `gpu_ms` is empty when no timestamp came back |
| `in_play` | 1 while the player is in the world and the game runs: the input pass ran within the last quarter second. 0 in a menu or a load |
| `in_vehicle`, `x`, `y`, `z` | in play only: whether the player sits in a vehicle, and where the camera's focus is |
| `engine_thread` to `vram_mb` | the once-a-second process sample, on the last row of each second and empty on the rest: engine thread and process CPU in percent, GPU usage, committed and private memory, the largest free block and VRAM in MB |

Rows are gathered as frames are presented and written once a second from a thread of the log's own,
so the last second before a quit is not in the file. Five minutes at 100 fps comes to about 2 MB.

## Combat log

Launched with `-combatlog`, DevTools writes a fight as one timeline to
`bin\devtools-logs\combat-<date>_<time>.log`, one file per launch and the last 20 kept. It listens on
FCSE's `combat` channel, so any mod can add its own lines by sending them there (the FCSE README's
Messaging section says how), and it sends its own: every bullet, blast and blade that hits the
player, every one the player lands on a soldier, and a soldier's death by anything else. Each line
carries the time and the plugin that sent it; a soldier is named by his entity id, the same in every
line about him:

```
19:30:41.512 [combatoverhaul] soldier 3A802DED shot at player: chance 0.66 (recoil 1.00, sighting 1.00, crossing 1.00, shaken 1.00) at 58.6 m, 2.6 s on him, at the torso, hit; visibility 0.77, assault rifle; the player standing at 0.0 m/s
19:30:41.513 [DevTools] player hit: pierce level 10, torso, at 58.6 m, health 495 -> 231 of 495, by 3A802DED (Hardcore, act 1, hit locations off)
19:30:43.020 [DevTools] player died: killed by 3A802DED at 58.6 m
19:30:39.877 [DevTools] soldier 3A802DED hit: pierce level 8, torso, at 58.0 m, health 250 -> 146 (Hardcore, act 1, hit locations on)
19:30:39.878 [combatoverhaul] soldier 3A802DED suppressed: hit, he panics at 58.6 m
19:30:40.101 [DevTools] soldier 7C000123 died, not by the player: stim type 4 level 1000
```

`fight_report.py` reads a combat log and reports it: totals by range, each death with who fired in
the 10 s before it, each soldier from his first shot to his last, and flags for what should not
happen, such as a shot with no chance or a death within 2 s of the killer's first shot. Shots,
suppression and fire discipline are Combat Overhaul's lines:

```
python fight_report.py                          the newest combat log of FC2_GAME, or of the session's game copy
python fight_report.py <file>                   a combat log, or an fcse.log without hits
python fight_report.py --at 19:30:43            the lines in the 10 s before that time
python fight_report.py --soldier 3A802DED       every line about one soldier
```

## Savegame launch

`-load` opens the save and parses it correctly, then dies in what it does next: a validation pass
that resolves the save's records against engine registries by name. The command line is dispatched
from `InitDuniaEngine+0x52C` and those registries are not built until `CCryEngine::Initialize` at
`+0x10CF`, so the pass always runs against an engine that does not exist yet and faults on the first
registry it reads.

The fix skips the pass while the engine is absent, returning the pass's own "resolved cleanly"
result; once the engine is up it runs untouched. Skipping is safe rather than merely expedient: the
pass discards every lookup result, and its only durable effect is a flag on a registry that has not
been constructed, so before the engine exists there is nothing for it to accomplish.

The save name needs its extension — `-load <name>.sav`, not `-load <name>`. That part is not a bug:
the parser takes the basename verbatim and appends nothing, so a name without `.sav` genuinely
matches no file.

## Credits and licences

Skip intro and skip title screen are ported from [FC2JackalFix](../../tools/third-party/FC2JackalFix)
by Joshhhuaaa and TGP482, and each file names the module it came from. Those files are covered by
FC2JackalFix's licence, reproduced in full:

```
MIT License

Copyright (c) 2026 Joshhhuaaa, TGP482

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

## How a feature finds the code it patches

Every site *in `Dunia.dll`* is found one of two ways. The fixes and options patch code inside a
function — a branch displacement halfway down a loop — so they use
`FCSE::Relocation{FCSE::Pattern(...)}`, matched on the bytes about to be replaced, rather than the
address library, which is keyed by exact entries: function starts and data addresses. The console
bridge and the weather hooks are the other case, all function starts and globals, so they use the
library directly.

Direct3D is reached through the engine's own device class, by the same two ways: its `Reset` from
the library, and its `EndScene` and the `Present` call inside its `Present` by pattern. DirectInput
is neither. Its functions live in `dinput8.dll`, shared by every object in the process, so the
overlay builds one object of its own, reads the vtable, and hooks by index.

A pattern is one mechanism doing three jobs: it finds the code, it verifies the code is
what the feature was written against, and it works on any build whose code still looks the same
rather than only the two that are mapped. FCSE reports a pattern that matched in more than one place
as no match at all, so a feature either lands on its one site or logs that it could not.

Every pattern is checked against both shipped `Dunia.dll` builds, parsed straight out of these
sources, by `scripts/verify_patterns.py`: exactly one match on at least one build, never two on any.

## Building

```
.\build.ps1
.\build.ps1 -Config debug
.\build.ps1 -Install "C:\Program Files (x86)\Steam\steamapps\common\Far Cry 2\bin"
```

Needs the same x86 MSVC toolchain as FCSE. Its whole dependency *on FCSE* is
`tools/FCSE/include/fcse_api.h`, the one header a third-party plugin would copy out of the tree, and
it never reaches into `tools/FCSE/src/`. No .NET SDK, unlike FCSE: DevTools embeds no `.mgb`
layouts, so JackAll is not in its build.

The overlay adds one third-party dependency, Dear ImGui, pinned at `v1.91.5` in
`include/devtools_imgui.cmake` and cloned by CMake at **configure** time. So the first configure needs `git` and a network connection; an offline machine
fails there rather than at compile. It is built from source into `DevTools.dll` — there is no second
file to install.

`.\verify_build.ps1 [-Config debug]` checks the properties of a built `DevTools.dll` that fail
*silently* — x86, static CRT, the `FCSE_Load` export, and the `DevTools_GetOverlayAPI` export other
plugins find the overlay by. Each leaves a plugin, or another plugin's window, simply never there,
with FCSE itself starting up perfectly. Both it and the build run before a release is packaged
(`.github/workflows/devtools-release.yml`, producing `devtools-{version}.zip`).

There is no test suite, deliberately. DevTools is byte patches and hooks against a live `Dunia.dll`;
it holds no pure logic worth a suite, and stubbing the engine to manufacture some would test the
stub.

## Installing

1. Install FCSE (`FCSE.exe` next to the game's `FarCry2.exe`).
2. Drop `DevTools.dll` into `bin\plugins\`.
3. Launch `FCSE.exe`.

## Verification

*(automated — CI)* The release build and `verify_build.ps1`.

*(automated — local, needs the game)* `python ..\..\scripts\verify_patterns.py` re-checks every byte pattern
against both shipped `Dunia.dll` builds. It cannot run in CI, because that would mean putting a copy
of the game in the repository. Run it after touching a pattern.

Everything below needs a real install:

- `bin\fcse.log` shows `DevTools loaded`, then `-load: savegame launches skip the post-load pass
  until the engine exists`, `intro videos skipped`, `title screen skipped` and `multiple instances:
  another copy of the game may start alongside this one`.
- **Multiple instances** *(not yet run)*: with one copy running windowed, `FCSE.exe` again opens a
  second window.
- **Savegame launch** *(run, works)*: `FCSE.exe -load <name>.sav` boots straight into that save.
- `bin\fcse.ini` gains a `[DevTools]` group with `Developer console = false`.
- Toggling Developer console logs `developer console: on` or `off`; a build where a gate could not
  be found says so instead of failing quietly.
- **In-game, not yet run against this plugin**: with Developer console on, `~` then `?` lists
  `load_level` and friends, and `console_dump_elements` writes `ConsoleElementsDump.txt`.
- **Command API** *(run, works — GOG v1.03, 2026-09-05)*: `bin\fcse.log` shows `game thread: hooked
  the frame update at 0x104C2510` and `console: command API ready`. That address is the GOG one,
  translated by the address library from the Steam address the source names, so this is also the
  build-agnostic path confirmed on a build nobody opened. With nothing calling the catalog yet,
  exercising it takes a temporary job posted from `FCSE_Load`, with `Developer console = false`:

  ```cpp
  DevTools::GameThread::Post([] {
      DevTools::Console::Print("DevTools: command API online");
      DevTools::Console::Execute("console_dump_elements");
  });
  ```

  `ConsoleElementsDump.txt` was rewritten with the option **off**, at a timestamp matching the
  `console: > console_dump_elements` log line to the second. That command is developer-gated, so
  that one file proves the whole path: the string laid out as the engine's own, the call into
  `CXConsole::ExecuteString`, the queue draining on the game thread, and the developer flag the API
  raises for itself rather than relying on the option.
- **Overlay windows** *(not yet run)*: with Sky Overhaul installed alongside, `bin\fcse.log` shows
  `overlay: added the 'DevTools' window` and later `overlay: added the 'Sky Overhaul' window`. Home
  lays the two out side by side under the bar, either can be dragged, closing one lists it in the bar
  and a click brings it back where it was, and closing the last gives the game its input back.
- **Weather controls** *(not yet run)*: `bin\fcse.log` shows `weather: hooked` for the rain roll, the
  wind push and the rain update. On the Environment tab, Storm forced to 1.00 reads storm 1.00 at
  override weight 1.00 and the sky turns stormy; Rain On under a clear sky starts rain at once, its
  intensity climbing over five seconds; Wind Off stills the trees, and 250 bends them and slants the
  rain.
- **Spawner** *(not yet run)*: on the Spawner tab, Datsun puts a Datsun 8 m ahead, facing the way
  the player faces, which drops onto its wheels and can be driven. The Lua tab shows the
  `SpawnEntityFromArchetype` line it ran.
- **Spawner soldiers** *(seen 2026-10-25 with squad size 1)*: in the test range, Red faction's
  Assault, Caucasian put a soldier 25 m ahead, facing you, and he opened fire at once.
- **Tabs** *(not yet run)*: the row shows Armory, Spawner, Range, Lua, Diagnostics and Weather. More
  opens Cheats as a seventh tab, which goes away when another tab is clicked. Ticking Cheats keeps it,
  and it is still there after a relaunch, with `Tabs=` in `bin\DevTools-config.ini` listing it.
- **Armory** *(seen 2026-10-30)*: AK-47 draws an
  AK-47, the gun of its class lies at your feet, and the tab reads `reliability 1000 of 1000`. With
  Ammo at 35, the HUD shows 30 and 5. Firing lowers the slider. The gun lasts about 50 magazines.
  Clicking AK-47 again refills and restores it and drops nothing.
- **Remote control** *(run, works, GOG v1.03, 2026-10-30)*: with `-devtoolsremote`, `fcse.log` shows
  `remote: serving on \\.\pipe\DevToolsRemote`. fc2drive's scenarios gave and fired guns, teleported
  1.5 km across world1 with the world loaded on arrival, took a pickup with `use`, and replayed a
  recording. On 2026-11-09 `look` set yaw and pitch exactly; `entity player CPawn` read the player's
  1025 of 1025 health and `has` true, `CVehicle` false; `spawn` gave a rifleman's id, `entity` read his
  250 health, `clear` removed him and a wrong archetype was refused; `sight` saw him from 14.7 m;
  `setting [UFCP] Field of view` at 110, 65 and 87 moved the camera's field of view to 124.6, 80.7 and
  103.4 degrees, those 4:3 angles widened to the 16:9 screen; `pause on` held the camera still; and
  leaning right rolled the camera +14.9 degrees.
- **Range** *(seen 2026-10-25)*: Rifleman at 10 m put the player at the duel lane's start facing
  him and spawned him on a guard post. He stood facing the player for about 7 s before he noticed
  him, so the scenarios no longer use guard posts. Not yet run since that change.
