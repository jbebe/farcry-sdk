---
sidebar_position: 14
---

# RealTree wind — how trees sway

:::info[Verified via reverse engineering]
Read in the symbol-bearing `FarCry2_server` and matched in the Steam and GOG v1.03 `Dunia.dll` by
structure and constants; the step's constants, its gust read and its per-branch draw were checked in
`Dunia.dll` directly, and the simulation sharing, the yaw and the wind's units were also seen in game
(GOG v1.03). Addresses are Steam's unless marked GOG; for the four step functions and
`SimulateLeaves` Steam = GOG + `0xDB90`, and the step's constants at Steam `0x10F985xx` sit at GOG
`0x10EF15xx` (Steam = GOG + `0xA7010`). Names with a `server` address are the server's and were not
located in `Dunia.dll`.
:::

A [RealTree](../file-formats/rtx.md) is a branch skeleton the CPU bends every frame. No tree shader
moves anything: the trunk and branch vertices take their node's posed position and direction from a
dynamic vertex stream, and each leaf card is fixed to its node.

## Where the wind comes from

`CDynamicEnvironmentManager::ApplyWindToEnvironment` (`0x10118AE0`) reads the manager's wind force at
`+0x3D8` and its direction in degrees at `+0x3DC`, and hands both to `RTxcManager::SetWindForce`
(`0x10465210`) and `SetWindDir` (`0x10465700`). The manager keeps one wind vector, its direction
`(cos d, sin d, 0)` times the force. `SetWindForce` remaps a force above 80 to `4.25 f − 260`, caps it
at 250, and retunes two Perlin generators from it: the gust, about 2.5 cycles a second up to 3.5 in a
gale, and a second one from 3 to 10.5 that the leaves' cloth is thought to use.
`RTxcManager::BypassWindForce` (`0x10466930`) holds a force of its own and ignores the manager's until
it is handed a negative one. A direction of 0 degrees blows toward +X. In GOG the `RTxcManager` global
is `0x11561350` and the manager's vector is at `+0x1D0` and `+0x1D4` (read statically).

### The wind in the tree block

Each simulation's block holds the manager's vector as it stands, in the world frame, at
`+0x41C`, `+0x420`, `+0x424`: the direction `(cos d, sin d, 0)` times the force. `SetWindDir` keeps the
vector's length and turns it; `SetWindForce` (server `0x0997d530`) sets the length `f` to `f` up to
80, to `4.25 f − 260` above 80, capped at 250, and a force of 0 or less gives `(1, 0, 0)`. So a force
of 80 reads 80, 100 reads 165, and 120 and above read 250 (RE-verified). The block read 250 for an
environment wind force of 150, 40 for 40, and about 69.4 under the test world's own weather (seen in
game, GOG v1.03). The step multiplies the vector by 10000 on its own (below).

## One simulation for many trees

An `RTxcSimulation` is not one tree's state. A species' trees share a skeleton, and the engine groups
them: `Attach` (GOG `0x10459910`) gives a tree a compatible simulation, one of the same skeleton
whose turn is its yaw rounded to a multiple of `360 / N`, and only if there is none calls
`CreateSimulation` (GOG `0x10458D70`), which writes that rounded turn at `+0x4BC` of the simulation.
`N` is one of three keys of the quality element in
`defaultrealtreeconfig.xml`, by the species' size class:

| Quality element | `NbRotationSmallTrees` | `NbRotationMediumTrees` | `NbRotationLargeTrees` |
|---|---|---|---|
| `UltraQuality` | 3 | 2 | 2 |
| `HighQuality` | 3 | 2 | 1 |
| `MediumQuality` | 2 | 2 | 1 |
| `LowQuality` | 2 | 1 | 1 |
| `LegacyQuality` | 3 | 2 | 1 |
| `CustomQuality` | 3 | 2 | 1 |

`CustomQuality` is the element the PC build uses. With its 3, 2 and 1 a tree's turn can lie 60, 90
or 180 degrees from the turn its skeleton is posed for (half a step each way). With all three set to
16, the skeletons' turns took exactly the sixteen values 0, 22.5, … 337.5 degrees, and every member
tree's own turn lay within 11.25 degrees of its skeleton's (seen in game, GOG v1.03). How a species
is sorted into small, medium or large is not traced.

Every further step is another skeleton to step and draw. With 4, 6 and 8 in place of 3, 2 and 1, and a
plugin holding the step to 60 times a second, a frame took about 0.5 ms longer at 190 frames a second
(measured at two savannah spots in `world1`, GOG v1.03). The engine's simulation thread stayed at its
stock load, and where the time goes was not found.

The job reads a simulation's mode at `+0x468` of its block (`+0x488` of the simulation, copied from
`+0x4C0`):

| Mode | Simulation | What the job does |
|---|---|---|
| 0 | Shared original: many trees, their count at `+0x4C4` and a list of their handles at `+0x4E0` of the simulation | Steps and rebuilds the skeleton once for all of them |
| 1 | Unique clone, made by `CloneSimulation` (GOG `0x10458E50`) for one tree | The same step and rebuild, for that tree alone |
| 2 | Restore, a clone | Steps and rebuilds, then lerps the dynamic records' `+0x0C` to `+0x28`, direction and position toward the template's by the factor at `+0x46C` of the block, and rewrites the vertex stream (truncating); the lerp treats whatever sits in `+0x0C` to `+0x28` as plain floats |
| 3 | Identity, a clone | Calls neither step nor rebuild: copies `+0x0C` to `+0x28`, direction and position from the template and rewrites the vertex stream |

Every simulation stepped in a test world was mode 0, and its roughly 100 trees ran on 51 of them
(seen in game, GOG v1.03). Modes 1 to 3 are read statically; a clone's parent is recorded in
`RegisterStreams` (server `0x099B13A0`) and `ReturnClonedToOriginal` (GOG `0x10458AF0`) destroys it.

## The step

Each frame the `RealtreeUpdate` job (`0x10487D10`; GOG `0x1047A180`) runs, in this order,
`SimulateNodes` (`0x10485110`; GOG `0x10477580`); `LianaPhysics` (GOG `0x10473CF0`) if the block's liana
count at `+0x460` is above 0; then either `PalmPhysics` (GOG `0x10474420`) and `RebuildNodesPalms`
(`0x10484F00`; GOG `0x10477370`) when the palm flag is set, or `RebuildNodes` (`0x10484BB0`; GOG
`0x10477020`); then the mode 2 or mode 3 work above; the bush effects; `SimulateLeaves` if the tree has
cards; and `SimulateSoftbody` if the block's softbody byte is set. Only trees drawn the frame before
are stepped, within the quality profile's cost budget; the rest stand still, as [the next section](#who-steps-a-simulation)
sets out. Medium and Low vegetation quality set `Simulation` to 0 in `DefaultRealtreeConfig.xml`, and
trees there do not sway at all. The step is a scheduled job (`CJobScheduler::ScheduleJob`); how many
threads run it is not traced.

### The yaw the step reads

The step turns the wind into the tree's frame by `Rz(−yaw)`, with `yaw` in degrees at `+0x410` of the
block (`+0x430` of the simulation). That field was 0.00 for every simulation in every run, while the
simulation's own `+0x4BC` held the skeleton's turn (seen in game, GOG v1.03). The simulation's
constructor (GOG `0x1045E090`) copies `+0x4BC` to `+0x430` before `CreateSimulation` writes `+0x4BC`
(read statically), so the copy is of a value not yet set. So the stock step bends every skeleton of
a species as if it faced the same way, and each tree is then drawn at its own turn.

A tree's frame maps to the world by a plain turn about Z, `world = Rz(yaw) · tree + position`, the
same form as the server's `RTxcTree::GetWorldPosition` (`0x0999c6e0`). In game, a trunk tilted
toward the tree-frame direction `Rz(−yaw) · (1, 0, 0)`, with the skeleton's turn from `+0x4BC` as
`yaw`, tipped every plant toward world +X (seen in game, GOG v1.03).

### The spring

Every branch is one damped angular spring, two angles and their velocities, kept on the node that
starts its last segment (`first + count − 1`). The step runs from the last branch to the first, so
children go before their parents:

```
w      = Rz(-yaw) · wind · 10000            the wind in the tree's own frame
t      = clamp((|w| − 50) / (250 − 50))     the blend between the light-wind and strong-wind values
gust   = t · |g0| + (1 − t) · |pool[i]|     g0 the shared gust, pool[i] a per-branch draw,
         or 0 when pool[i] < −0.4            i advancing by one per branch stepped
F      = w · gain · gust + load + gravity
Fa     = Fx − dx · Fz,  Fb = Fy − dy · Fz    all of F negated first when the node points down
accel  = invI / mass · (Fa|Fb − K · (angle − rest − parentOffset))
vel   += dt · accel;  angle += dt · vel;  vel *= damping^dt
```

`K` is the node's stiffness, about `E · π r⁴ / 4`, times the branch's factor. `gravity` is
`−7.5e6 · 0.5 · mass · length` of the node, times a per-tree scale at `+0x428`, with the node's own
mass from the skeleton, not the branch's. A branch at rest in still air sits where gravity and `K` balance, so its
stiffness factor sets the still-air pose and its mass and damping do not. `dt` is at `+0x470` of the
tree's block and the yaw at `+0x410`. The wind's part of `F` is always along the wind, never against
it.

`load` is the node's load slot, `+0x2C` to `+0x34` of its dynamic record, emptied by every step. Two
things fill it: the hits and blasts below, and the branch's children. After a branch of more than two
segments is stepped, it adds its own load slot, times the tree's factor at `+0x42C`, to its parent
branch's. Only that load goes up, never the branch's own wind force, and a branch of two segments
passes nothing.

### How a branch points

A node's direction is held as two angles in the tree's frame, both measured from upright:

```
d = (sin a, sin b · cos a, cos b · cos a)
```

`a` tilts the node toward the tree's x axis and `b` toward its y axis. The step turns the force into
the two angles as `Fa` and `Fb` above, which is right only near upright:

- **An upright branch bends along the force.** A trunk or a vertical limb leans downwind.
- **A branch lying along the wind is pitched up or down** instead of left alone.
- **A branch lying across the wind, along the tree's x axis, cannot swing sideways at all**: at
  `a = ±90°` the angle `b` no longer moves it.
- **Branches answer one wind differently**, since a tree's spreading branches point their own
  ways in its frame.

### Posing

`RebuildNodes` walks the branches from the first to the last. The trunk's first node is never written.
Every other branch's first node takes the posed
position of the node it grows from and adds that node's deflection (`angle − rest`) to its own
angles. Each node then adds its own deflection to the next one's, so a branch's bend and its
parents' add up along it. A node's direction from the formula above goes to `+0x38` of its dynamic
record, and the next node's position, this one's plus that direction times the segment's length, to
`+0x0` of the next. The vertex stream gets both as shorts: the position times the tree's scale at `+0x458` plus the
offset at `+0x45C`, the direction times 32767. Inside a branch the step shares the spring's
deflection out to the inner nodes by `(r_tip / (r_i + 0.001))^P`, so a branch bends along its length
and the most where it is thin.

### The numbers per branch

Per branch, the `.rtx` holds eleven floats: the light-wind stiffness factor, mass, the share of
velocity kept over a second, gain and exponent at 1 to 5, the strong-wind ones at 6 to 10. A branch
is not stepped when its light-wind stiffness factor is below nought (the kapok's trunk, the big
jackalberry's roots), when it has fewer than two segments, or when the byte at `+0x24` of its record
is set. `RebuildNodes` still hangs such a branch on its parent's deflection, so it moves with what it
grows from; with that byte set it rebuilds only its first node and the rest stays where it was. The
step reads the numbers from one array per species, and the job's input and output streams for them
are the same array, so a value written there holds for every tree of the species until the species
is reloaded.

The gust is read once per simulation, before its branches: at `0x104852CB` the step loads `g0` and
stores its absolute value at `[esp+0x14]`, where every branch's force reads it, with the block in
`esi` (branch count at `+0`, the world wind at `+0x41C`, the palm flag at `+0x464`) and
the job's streams in `edi` (the noise pool at `+0x0`, the branches at `+0x4`, the numbers at `+0xC`,
the nodes' dynamic records at `+0x14`, their geometry at `+0x1C`, the tree's block at `+0x4C`).

## What follows from it

- **The blend never leaves the strong-wind values.** `|w|` is the force times 10000, so `t` is 1 for
  any wind; the light-wind values are never used, and a per-branch draw only for its cut-out. The
  blend's two ends are loaded from `0x10F985E8` (50, shared with the palms) and `0x10F985EC` (250).
- **A branch loses the wind on a frame its draw falls below −0.4** (`0x10F985D4`). The draws come
  round a pool of 25 noise values (seen in game, GOG v1.03), the tree's place in it kept at `+0x414`
  of its block and the pool's size at `+0x418`.
- **Every tree pulses together.** The gust is one absolute-value noise shared by every branch of every
  tree, so the force swings between nothing and about twice its mean several times a second. A tree
  leans downwind on average, but by little against that swing, and reads as rocking.
- **The trunk does the moving.** In a gale a shipped tree's trunk bends 10 to 15 degrees and swings
  by 5 to 8 either way, while its twigs bend about 6 degrees beyond the branch they grow from: the
  crown rocks as one block (measured from the step's own angles, GOG v1.03).
- **Two things keep a stand from leaning one way, and each does a different part.** Inside a tree,
  the two-angle form above makes every spreading branch answer the wind by which way it points, so
  with the trunk held stiff and the branches let free no common direction reads in the crown. Between
  trees, the yaw of zero bends every skeleton of a species as if it faced the same way, and each tree
  is drawn at its own turn, which the rotation counts leave up to 60, 90 or 180 degrees from its
  skeleton's: the lean's world direction is then different for every skeleton. With the skeleton's
  own turn as the step's yaw the lean pointed the same way for every plant (seen in game, GOG
  v1.03).
- **A leaf shows its whole chain.** A card pinned to a twig moves with the twig, its branch, its limb
  and its trunk added up; one pinned to a trunk node moves with the trunk alone. Tuning one branch's
  spring changes only its own part of what its leaves show.
- **The numbers set one spring a branch, and a branch can be a whole leader.** In most savannah
  species the trunk is a single branch running on through the crown to a leafy top
  ([branches](../file-formats/rtx.md#branches)), so whatever is chosen for it holds from the ground
  to that top.

## Who steps a simulation

All addresses are GOG `Dunia.dll`, read in the decompile and disassembly unless marked inferred. The
server has the same call structure (`AdvanceTime` `0x09983940`, `SimulationRequired` `0x09984160`),
its manager offsets 8 below the client's.

**The caller.** The only caller of a simulation's `Simulate` (`0x1045AC30`, vtable `0x10DCD848` slot
`+0x20`) is the manager's `AdvanceTime` (`0x10459C90`). Each frame it builds one list of simulations
and calls `Simulate` once on each, with the step's `dt` and the manager's job list. It does so with
four or five calls of `CollectActivatedSimulation` (`0x104587F0`) over the manager's per-physics-status
arrays (`+0x88`, `+0x98`, `+0xA8`, `+0xB8`, `+0xC8`), then splits clones of mode 2 and above into a
second list that gets the same call after the job list is kicked (`0x102B11B0`). `Simulate` schedules
the simulation's job (`ScheduleJob` `0x102B0CB0`, job at `+0x6A0` of the simulation) and returns 1,
which `AdvanceTime` ignores.

**Required.** `SimulationRequired` (`0x1045A3E0`) decides whether a simulation joins the list:

```
required = not collected yet this frame        sim+0x15 == 0
        && not stamped this frame              sim+0x0C != manager+0x1FC
        && (rendered recently                  sim+0x4DC != 0
            || a clone depends on it)          sim+0x10  != 0
```

A required simulation is appended and marked collected (`0x1045A410` sets `+0x15`). One that is not
required is not stepped: its pose stays, and a not-rendered timer update (vtable `+0x78`, with `dt`)
runs in its place, whose timers reset it later. A clone's parent (`+0x10`) is therefore stepped
whether or not anything draws it.

**Rendered recently.** `+0x4DC` is set by the renderer's sweep, below: a tree counts as rendered when
its tree component's frame stamp is within the last two render frames (`c+0x48 >= lastThread − 2`).
So a tree nobody drew in the last two frames is not stepped, and a tree newly in view was not rendered
the frame before, so it is drawn with its stale pose for one frame and first stepped the next. The
engine does this for every tree that comes into view.

### The cost budget

`AdvanceTime` runs the budget when the quality config's int at `+0x18` is nonzero (config object at
`DAT_11561358`): `0x104572D0` sorts the list ascending by `sim+0x4C8`, then `0x10456660` walks it.
`+0x18` is the `BudgetSimulation` attribute of the profile in `defaultrealtreeconfig.xml`
(`RegisterProperties` `0x10454BE0`, `BudgetSimulation` string `0x10DCD5FC`), and every profile of the
stock file sets it, 250000 to 500000, so the budget is active at every quality setting. `BudgetManagementOn`,
which the file also carries, is not a string anywhere in `Dunia.dll`: the engine never reads it
(searched for "Management"; the registered budget properties are Regen, Identity, Restore, Unique and
Simulation).

The walk (client `0x10456660`, shape also read in the server's `CheckSimulationCost`):

```
remaining = budget - cost(list[0])
for i = 1 ...  while remaining > 0:  remaining -= cost(list[i])
```

The simulation that takes `remaining` to 0 or below, and every one after it, is dropped: not stepped
this frame (`Collected(false)`, removed from the list). The nearest is always kept. With the same view
the same simulations are dropped every frame. A dropped simulation is still drawn with its last pose,
and the renderer's sweep still marks it rendered, so it is required again the next frame and meets the
budget again.

`GetRealtimeCost` (vtable `+0x30`, `0x10459F70`) is `nodes · 10 + cards · 2` from the static skeleton
(`+0x10` its node count, `+0x28` its card count; the constants are the ints at `0x10EF156C` and
`0x10EF1570`). Branches and modelled leaves are not counted. The stock `rt_tree_acacia` has 126 nodes
and 104 cards and costs 1468; `rt_tree_acacia_big_a` has 163 and 235 and costs 2100. So 500000 buys
some 240 to 340 skeletons of that size.

### The distance and the rendered flag

`sim+0x4C8` (the sort key), `+0x4DC` (rendered) and `+0x4CC` to `+0x4D4` (the view point measured from)
are written only by `WasRenderedLastFrame` (`0x1045ABF0`, `this` the simulation, args rendered flag,
squared distance, view point): `+0x4C8 = sqrt(dist2)`, plain metres. Its only caller is the renderer's
sweep `0x10505480` (reached through the data reference at `0x10DE8D8C`, a vtable). The sweep walks the
tree map at `this+0x70` and, for each tree in it, takes the simulation (`0x104565B0`) and the tree's
component (type id `DAT_10EEF078`), and passes `rendered = c+0x48 >= lastThread − 2`,
`dist2 = c+0x4C` and view point `c+0x50`.. (no component: not rendered, `FLT_MAX`). It tests no
quality config. So:

- The values are written every frame the sweep runs, with or without the budget, for every simulation
  that owns at least one tree in the map; a simulation with none keeps its old values.
- A shared simulation (mode 0) has many trees in the map, and each iteration overwrites the last: the
  value left is the last tree visited in map order, not the nearest and not an OR of the rendered
  flags (read from the disassembly, no compare). A clone holds one tree, so its values are that
  tree's.
- The component's `+0x4C` is the renderer's cull's work: the squared distance from the pass's view
  point to the cluster element's members, the minimum over members and over that frame's main passes
  (`0x1038C590`, and its non-threaded twin `0x1038D1C0`; the stride of the member array is `0x20`
  with the position at the start). Which of the two writes it in a normal frame is not known.
- `AdvanceTime` computes no distance and the manager holds no camera position, so the distances are
  as the previous frame's cull left them, one frame old as the usual case (inferred); the rendered
  test accepts up to two.

A clone's own distance to the camera can also be had from its element (`sim+0x504`, `+0x04` to `+0x0C`
the world position, a clone only) and the camera at `view+0x1F0` to `+0x1F8`.

### The time step

`dt` is `FixedDeltatime` (config `+0x10`, float, string `0x10DCD610`) when that is above 0, else the
frame's `dt` clamped to at most 0.033. Every step gets that `dt`. The engine keeps no accumulated `dt`
per simulation: a frame a simulation is not stepped is lost to it, not carried.

### The step's end

`Simulate`'s last stores advance the noise pool's cursor (`sim+0x4A4`, field `+4` becomes
`(+4 + staticSkeleton+0x1C) % +8`, the branch count), so a frame not stepped does not advance it.
`Simulate`'s first two stores clear `sim+0x5AC` and `+0x5A8`; nothing in the RealTree code range reads
either back, and the one other writer of `+0x5A8` is a simulation method at about `0x10469660` that
sums the hybrid-leaf models' counts (`0x1045A090`) (inferred: counters of hybrid-leaf instances).

### What runs outside `Simulate`

`PreSimulate` (vtable `+0x28`, `0x10459F90`) stamps `sim+0x0C` with the frame and updates three small
timers. `PostSimulate` (`+0x2C`, `0x1045FFB0`) clears `sim+0x15` and, for mode 1 and up, runs
`UpdateCloneSpecific` (`0x1045FEA0`: timer at `+0x4F8`, mode transitions unique, restore, identity). It
reads no job output. Both run from the manager's lists, from the post-job pass `0x10459750` (called
from `Update` `0x104C2510`), which first waits on the manager's job list (`0x102B09D0`). That wait
is the only handshake with the jobs, and it is on the whole list: nothing waits on one simulation's
result, and no done flag, buffer swap or frame compare tied to a simulation's job was found.

### What a plugin may take from this

A plugin that returns from `Simulate` at entry on some frames
(`MOV AL,1; RET 8`, a thiscall with two stack arguments) leaves a state the engine itself produces for
a drawn tree, since the cost budget and a tree's first frame in view both leave a drawn simulation
unstepped. The pose is persistent memory the renderer re-copies every frame
([RealTree drawing](./realtree-drawing.md#how-the-pose-reaches-the-gpu)), and the hits and moving
objects below persist across the skipped call. On the call that does run, passing the sum of the
skipped frames' `dt` advances the springs and the forces' lifetimes by the time elapsed (inferred,
first order). Only modes 0 and 1: mode 2 and 3 clones lerp toward a template by a factor from
`RegisterStreams` (`0x1045A720`), whose `dt` dependence was not checked. A simulation a clone depends
on (`+0x10`) is stepped regardless of visibility, so skipping only changes how often. With each
simulation of modes 0 and 1 let through at most 60 times a second, no tree stood frozen and the trees
kept their lean (seen in game, GOG v1.03).

### Open

- Where the sweep `0x10505480` sits in the frame, and which of `0x1038C590` and `0x1038D1C0` writes the
  component's distance in a normal frame.
- The final reset of the moving-object count (see below), and the `dt` dependence of `0x1045A720`.

## Hits, blasts and breakage

Before each job `RTxcSimulation::ApplyForce` advances four lists of timed forces and drops the ones
run out: `RTxcNodeForce`, `RTxcTreeDirectionalForce`, `RTxcTreeDirRandomForce` and
`RTxcTreeSphericalForce`. A node force adds its vector to one node's load slot each frame it lasts.
`ApplyShootReaction` queues one for 0.03 s along the bullet's direction, of the strength at `+0x454`
of the tree's `RTxcSimulation` times 1e6, give or take a quarter at random. The step then takes these loads like any other,
so how far a hit moves a branch depends on the branch's mass and stiffness numbers.

The four lists (`+0x550` node forces, 0x18 bytes each; `+0x560` random, 0x20; `+0x570` directional,
0x14; `+0x580` spherical, 0x34) are drained only in `ApplyForce` (`0x1045A770`), the first call in
`Simulate`: each item's `AdvanceTime` adds its vector to the load slot of the tip (a node force) or of
every node, without scaling by `dt`, and subtracts `dt` from its remaining time, dropping the item at 0
or below. A `Simulate` that does not run leaves the lists intact and loses nothing; the step empties
the load slot after use. Moving objects (camera, NPC, vehicle) are state, not events: up to 5 entries
of `0xC0` bytes in the tree block from `+0x50`, count at `+0x30`, matched by object id and refreshed
by `PrepareMvObjectReaction` (server `0x0998CDC0`) in the simulation's own space. The bush effects
(`0x104782A0`, `0x10478E50`, `0x10479570`) read them every step and recompute from the freshly rebuilt
pose; `ApplyMvObjectReaction` (server) retires an entry when its object stops (flag at `+0xB4`, speed
under 0.001). A step that does not run only delays the effect to the next one that does. Where the
count is finally zeroed beyond that retirement was not found. Break and cut state lives in the
destruction object and changes outside the job; neither `Simulate` nor the step reads it, so it does
not depend on how often a simulation is stepped.

Breakage is `RTxcDestruction`: `Cut`, `RegisterBreakImpact`, `InactiveBranch` and `RestoreBranch`
(which queue a branch), `RestoreBuffers`, `ScaleOutUpdate` and `SetFallingMatrix` for the piece that
falls. `RTxcSimulation::ForceBrokenBranch` breaks a branch only where the quality config's byte at
`+5` is set. None of them sets a branch's `+0x24` byte: no code that writes it was found, and
`RegisterBreakImpact` refuses a branch that has it, so it reads as a flag of the species (read
statically). Fire and the leaves' death (`IgniteFire`, `GetDeadLeavesRatio`, `StartDefoliantFx`) do
not go through the step.

A broken branch is a separate rigid body, built at the moment of the break from `GetNodeInfo`'s
position, direction, length and radius, with capsules of seven floats each, placed at the tree's world
position plus its yaw-rotated node position. The inverse of the tree's yaw-and-position matrix is kept
in the broken record (`+0x10`, stride `0x70`, scale-out at `+0x54`). `RebuildNodes` and the step check
nothing about breakage: broken nodes keep being stepped and written, and a state word per node hides
them (byte 3, bits `0x30` and `0x40`). `RestoreBuffers` clears the dynamic record's `+0x44` byte for the
nodes of a restored branch; what sets it was not found (read statically).

## Leaves

`SimulateLeaves` (`0x104814C0`; GOG `0x10473930`) puts each card's centre at

```
centre = node + s · (alongNode · direction + offset)
```

from the node's posed position and direction, the card's distance along the node (card `+0x00`), the
[centre offset](../file-formats/rtx.md#leaf-cards) stored at card `+0x24`, and `s`, the regrowth
scale in the card's vertex stream. It writes the centre to the card's dynamic record (`+0x0C` to
`+0x14`) and to its stream entry. The offset is not turned with the node, and the corners are in the
static stream: a card moves with its node and never rotates (read statically). The jungle plants'
modelled leaves are a cloth simulation (`0x104834F0`, not traced), on only where the profile sets
`Softbody`. Leaf cards, trunk and branches all follow when only the node's posed position and
direction are written, in both the dynamic record and the vertex stream, with no detached leaves
(seen in game, GOG v1.03).

A card's burn life is kept in the fire's sphere array, not in the card's records or the vertex
stream: `RTxcFire` holds spheres at `+0x54` (count `+0x58`, stride `0x44`), each with its card index
at `+0x24`, the card's position at `+0x30` to `+0x38`, elapsed time at `+0x08` and the burn amount at
`+0x3C`, which rises and then falls (server `UpdateSphereFire` `0x0999FEB0`, `SimulateLeafFire`
`0x099A2900`). The draw takes a card's life from the `w` of its dynamic vertex colour; how the sphere's
value reaches it was not found. A trunk node's char is the `w` of its direction in the vertex stream,
and `RTxcFire` keeps a char float per node at `+0x8C` (server `BurnTheNode` `0x099A0FB0`, read, not
reconfirmed).

## Who reads the posed position and direction

The position (`+0x00`) and direction (`+0x38`) of a node's dynamic record are the interface to
everything else (read statically in the server and GOG):

| Reader | Reads |
|---|---|
| `RTxcNodeForce`, `RTxcTreeDirectionalForce`, `RTxcTreeDirRandomForce` `::AdvanceTime` (server `0x099B1A00`, `1A70`, `1C50`) | add to the load slot; nothing read |
| `RTxcTreeSphericalForce::AdvanceTime` (`0x099B1B00`) | position; adds to the load slot |
| `SimulateLeaves` | position, direction |
| `ApplyNPCBushEffect` (GOG `0x10478E50`), `ApplyCameraBushEffect` (`0x104782A0`), `ApplyFoldUnderVehicle` (`0x10479570`) | position, direction, length: they rotate directions and recompute later nodes' positions, then `RebuildCollidedNodes` rewrites the stream; they run after the rebuild and touch no angles |
| `GetNodeInfo` | position, direction, the `+0x44` byte, geometry length and radius |
| `RTxcFire::BurnTheNode`, `SimulateNodeFire` | position |
| `SimulateSoftbody` (GOG `0x10475960`) | position, direction |
| `PalmPhysics`, `LianaPhysics` | direction and position; they write them and the stream, and read no angle slots |

Of the dynamic record's angle slots (`+0x0C` to `+0x28`) only the step, the rebuild and the mode 2 and
mode 3 work above touch them.

## The job's streams and the tree block

`RealtreeUpdate` builds an `SRTJobParameter` on its stack from the stream splitter; the accessor is
GOG `0x102ADA30`. Each field is a pointer to an array of fixed-size records:

| Offset | Content | Stride |
|---|---|---|
| `+0x00` | noise pool, the float at `+4` | `0x28` |
| `+0x04` | branch records ([`.rtx`](../file-formats/rtx.md#branches)) | `0x28` |
| `+0x08` | per-branch numbers in | `0x2C` |
| `+0x0C` | per-branch numbers out: the step only copies the light-wind stiffness factor across | `0x2C` |
| `+0x10` | node records | `0x4C` |
| `+0x14` | node dynamic records | `0x48` |
| `+0x18` | node vertex stream | `0x10` |
| `+0x1C` | node geometry | `0x20` |
| `+0x28`, `+0x2C` | leaf-card vertex stream, leaf-card dynamic records, when the card count is above 0 | `0x0C`, `0x18` |
| `+0x4C` | the tree block | |

The per-branch numbers are, from `+0x00`: the summed segment lengths, then the five light-wind values
at `+0x04` to `+0x14` (stiffness factor, mass, damping, gain, exponent) and the five strong-wind
values at `+0x18` to `+0x28`.

The tree block (embedded in the `RTxcSimulation` at `+0x20`, `0x480` bytes; the simulation is the
block's address minus `0x20`, and the job holds no pointer to it):

| Offset | Content |
|---|---|
| `+0x000` | branch count |
| `+0x004` | node count |
| `+0x008` | leaf-card count |
| `+0x00C` | leaf-card array, `0x5C` each |
| `+0x010` | softbody byte |
| `+0x014` | modelled-leaf count |
| `+0x030` | count of moving-object entries, which start at `+0x50`, stride `0xC0`, each beginning `x, y, z, yaw`; `+0xA0` and `+0xA4` of an entry hold its kind (1 camera, 2 NPC, 3 and 4 vehicle) and `+0xA8` its result |
| `+0x410` | yaw, degrees |
| `+0x414`, `+0x418` | the noise pool cursor and size |
| `+0x41C` to `+0x424` | wind, world frame |
| `+0x428` | gravity scale |
| `+0x42C` | child-load factor |
| `+0x458`, `+0x45C` | vertex stream position scale and offset |
| `+0x460` | liana count |
| `+0x464` | palm flag; with it set only branch 0 is stepped and rebuilt, and the other branches are posed by `PalmPhysics` and `RebuildNodesPalms` from their own direction |
| `+0x468` | mode |
| `+0x46C` | mode 2's lerp factor |
| `+0x470` | dt |
| `+0x474` | moving-object info |

A node's dynamic record, `0x48` bytes:

| Offset | Content | Written by |
|---|---|---|
| `+0x00` to `+0x08` | posed position | rebuild; collision effects; the palm and liana work |
| `+0x0C`, `+0x10` | angular acceleration, scratch | step |
| `+0x14`, `+0x18` | angular velocity | step |
| `+0x1C`, `+0x20` | posed angles `a`, `b`, the parent's offset included | step, rebuild |
| `+0x24`, `+0x28` | the parent's deflection, its angle minus its rest | rebuild |
| `+0x2C` to `+0x34` | load | the force lists; the step empties the tip's and adds the child's to the parent branch's tip |
| `+0x38` to `+0x40` | direction | rebuild; collision effects |
| `+0x44` | byte, per-node flag read by `GetNodeInfo` | not found |

A node's vertex stream entry, `0x10` bytes, `SHORT4N` twice (the trunk shader's `RealTreeNodeLoc` and
`RealTreeNodeDir`, seen in `Dunia.dll`'s shader disassembly):

| Offset | Content |
|---|---|
| `+0x00`, `+0x02`, `+0x04` | position as `int16`: position times the scale at block `+0x458` plus the offset at `+0x45C`. The first node of each branch is truncated; the walk rounds to nearest even and wraps (GOG, read statically) |
| `+0x06` | radius; written by nothing in the job |
| `+0x08`, `+0x0A`, `+0x0C` | direction times 32767 as `int16`; a branch's last node takes its direction from the step, the others from the rebuild |
| `+0x0E` | char of the bark, 0 to 1; written by nothing in the job |

A leaf card has one entry in its own stream, `0x0C` bytes: the centre as three `int16`, packed like a
node's position, at `+0x00`; the regrowth scale at `+0x06`, 32767 full; and the colour at `+0x08`.
`SimulateLeaves` writes only the centre.

The shader decodes position as `v · scale + offset`, with the scale and offset of the tree's block
sent as a shader constant (`RTCompressionParams`).

## From a simulation to its tree

A mode 0 simulation serves many trees; a clone serves one. From a clone (read statically, with the
position and yaw also checked in game):

- `+0x500` of the simulation is the tree's handle, `+0x504` a pointer to its element (a
  `CTreeClusterElement`), 0 on a mode 0 original, so test it before use.
- In the element, `+0x04`, `+0x08`, `+0x0C` are the world position and `+0x10` the yaw in degrees,
  `+0x1C` the handle again. The position matched the placed coordinates of every tree checked, to
  0.1 m (seen in game, GOG v1.03). The server's `RTxcTree::GetWorldPosition` passes `+0x10` to `cosf`
  as radians; the client writes degrees there.
- The handle indexes the simulation info table, GOG `0x115630A4` pointing to a manager whose first
  field is the array base, 0x18 bytes a record: `+0x00` the simulation handle, `+0x04` the element.
- A tree's world position is its node position turned by its yaw plus the element's position.
