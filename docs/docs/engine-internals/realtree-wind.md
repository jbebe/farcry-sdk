---
sidebar_position: 14
---

# RealTree wind — how trees sway

:::info[Verified via reverse engineering]
Read in the symbol-bearing `FarCry2_server` and matched in the Steam `Dunia.dll` by structure and
constants; the step's constants, its gust read and its per-branch draw were checked in `Dunia.dll`
directly. Addresses are Steam's; GOG's are found by the same byte patterns. Names without an address
are the server's and were not located in `Dunia.dll`.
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
it is handed a negative one.

## The step

Each frame the `RealtreeUpdate` job (`0x10487D10`) runs `SimulateNodes` (`0x10485110`), then
`RebuildNodes` (`0x10484BB0`). Only trees drawn the frame before are stepped, within the quality
profile's budgets; far trees stand still. Medium and Low vegetation quality set `Simulation` to 0 in
`DefaultRealtreeConfig.xml`, and trees there do not sway at all.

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
- **Trees answer one wind differently**, since each stands at its own turn and its spreading
  branches point their own ways.

### Posing

`RebuildNodes` walks the branches from the first to the last. A branch's first node takes the posed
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

The gust is read once per tree, before its branches: at `0x104852CB` the step loads `g0` and stores
its absolute value at `[esp+0x14]`, where every branch's force reads it, with the tree's block in
`esi` (branch count at `+0`, the wind in the tree's frame at `+0x41C`, the palm flag at `+0x464`) and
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
- **That rocking is also what shows the wind's direction.** With the trunk held stiff and the
  branches let free, every spreading branch answers the wind by which way it points, and no common
  direction reads in a tree or across a stand of them (seen in game, GOG v1.03).
- **A leaf shows its whole chain.** A card pinned to a twig moves with the twig, its branch, its limb
  and its trunk added up; one pinned to a trunk node moves with the trunk alone. Tuning one branch's
  spring changes only its own part of what its leaves show.
- **The numbers set one spring a branch, and a branch can be a whole leader.** In most savannah
  species the trunk is a single branch running on through the crown to a leafy top
  ([branches](../file-formats/rtx.md#branches)), so whatever is chosen for it holds from the ground
  to that top.

## Hits, blasts and breakage

Before each job `RTxcSimulation::ApplyForce` advances four lists of timed forces and drops the ones
run out: `RTxcNodeForce`, `RTxcTreeDirectionalForce`, `RTxcTreeDirRandomForce` and
`RTxcTreeSphericalForce`. A node force adds its vector to one node's load slot each frame it lasts.
`ApplyShootReaction` queues one for 0.03 s along the bullet's direction, of the strength at `+0x454`
of the tree's `RTxcSimulation` times 1e6, give or take a quarter at random. The step then takes these loads like any other,
so how far a hit moves a branch depends on the branch's mass and stiffness numbers.

Breakage is `RTxcDestruction`: `Cut`, `RegisterBreakImpact`, `InactiveBranch` and `RestoreBranch`
(which queue a branch), `RestoreBuffers`, `ScaleOutUpdate` and `SetFallingMatrix` for the piece that
falls. `RTxcSimulation::ForceBrokenBranch` breaks a branch only where the quality config's byte at
`+5` is set. Which of them sets a branch's `+0x24` byte is not traced. Fire and the leaves' death
(`IgniteFire`, `GetDeadLeavesRatio`, `StartDefoliantFx`) do not go through the step.

## Leaves

`SimulateLeaves` (`0x104814C0`) puts each card at its node plus a fixed offset along the node's
direction, scaled by its growth: a card has no motion of its own. The jungle plants' modelled leaves
are a cloth simulation (`0x104834F0`, not traced), on only where the profile sets `Softbody`.
