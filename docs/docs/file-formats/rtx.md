---
sidebar_position: 16
---

# `.rtx` — Realtree Vegetation

:::info[Verified via reverse engineering]
The geometry below is read out of `RTxcManager::LoadSkeletal`, `RTxcManager::SetSkeletalPointer` and
`RTxcSkeleton::InitLOD` in the symbol-bearing `FarCry2_server` binary, and every stride is confirmed
against all 104 shipped `.rtx` files. What the sway reads from those structures is in
[RealTree wind](../engine-internals/realtree-wind.md); the state for defoliation, fire and branch
breaking is not decoded. Where this page says a value is read in the server, that is
`FarCry2_server`'s code; where it says read from stock data, it holds over the shipped files.
:::

`.rtx` is the asset format behind Far Cry 2's vegetation: the trees and large plants that sway, burn,
shed branches and lose leaves. It is a simulation asset rather than a static mesh; see
[`RTxcManager`](../engine-internals/architecture.md#rtxcmanager--rtx-is-a-live-vegetation-simulation-not-a-static-mesh)
for the runtime class taxonomy.

A species is a **branch skeleton** — a tree of tapered tube segments — with foliage hung on it, as
either flat cards or modelled leaf meshes. Nothing but the modelled leaves ships as triangles: the
branches are skinned from the skeleton at runtime.

## Inventory

104 `.rtx` files ship, all under `graphics\vegetation\<biome>\realtrees\`, mostly in **`worlds.fat`**
with eight more in the DLC archives. Observed sizes run from 40 KB to 250 KB.

## It is a memory image, not a chunked file

The file is a dump of one heap allocation. Every internal pointer was a live address on the machine
that saved it, and **no offsets are stored** — the engine recovers them by re-walking the arena in
the order it originally packed it, which is what `SetSkeletalPointer` does. A reader has to repeat
that walk exactly; one stride wrong and everything after it desynchronises silently.

The stale pointers are still in the file, and they are useful: subtracting the save-time base
recovers the original offset of every array, which is how the walk below was checked. The base is
`u32@0x58 - 0x240` of the skeleton arena (equally `u32@0x5C - 0x220`), always 16-aligned, and it differs from file to
file.

## Container framing

```
+0x00  u32   size of section A
+0x04  u32   size of section B (0 when absent)
```

`sizeA + sizeB == fileSize - 8`. Section B is a trailing block that `LoadSkeletal` is not given and
that nothing below reads. It is present in 62 of the 104 files and is a **Havok 5.5 packfile**: a
16-byte prefix (`0x1A`, `0`, two stale pointers into `ntdll`) and then the packfile, whose magic
`0x57E0E057 0x10C0C010` sits at +0x10. It is kept as an opaque block. The header the engine parses
begins at **+0x08**, and every offset in this section is relative to that:

```
+0x00  u32     0x88 — version tag, rejected if it is anything else
+0x04  u16     tree type (asserted < 4): 1 on every species with modelled leaves, 0 on the others
+0x06  i16     variant (0, 1 or 2)
+0x08  u32     size of an optional prefix block (0 in every shipped file)
+0x0C  u32     size of the skeleton arena
+0x10  char[256]  asset path, e.g. graphics\Vegetation\Desert\Realtrees\HY_Aloes_01
```

The skeleton arena follows at `+0x110` (after the optional prefix block, which never occurs), runs
for the size at `+0x0C`, and the material table follows it.

The embedded path often ends in **`.rta`**, an authoring extension that ships in no archive.

## The skeleton arena

Its first `0x220` bytes are the `RTxcSkeleton` header. The counts that drive the walk, and the fields
the AI's [vegetation check](../engine-internals/ai.md#bushes-and-trees) reads:

| Offset | Meaning |
|---|---|
| `+0x00` | `i32` species kind: 0 standard, 1 bush, 2 liana, 3 palm, 4 canopy, 5 mountain bush, 6 acacia, 7 bachia, 8 grouped plants, 9 bush with collision (read in the server, not checked against the models) |
| `+0x08` | `float` camouflage, how much of a soldier's view the species hides: 0.9 for every savannah bush |
| `+0x0C` | FxID (read in the server) |
| `+0x10` | node count |
| `+0x1C` | branch count |
| `+0x28` | leaf-card count |
| `+0x34` | modelled-leaf count |
| `+0x60` | the species' box from its foot, six `float`s, the least corner then the greatest |
| `+0x78` `+0x90` `+0xA8` | the boxes of the trunk, the branches and the leaves, six `float`s each |
| `+0xC0` | the sphere its camouflage counts in, from its foot: a centre, then a radius |
| `+0x180` | count of [card types](#card-types), stride `0x34` |
| `+0x220` | render block, `0x20` bytes — counts at `+0x08` and `+0x0C` size two more arrays |
| `+0x240` | location block, `0x20` bytes |

Most of the header is derived from the arrays rather than authored; every rule below holds in all
104 files, and a writer recomputes it:

| Lane | Value |
|---|---|
| `+0x14` `+0x18` `+0x20` `+0x24` `+0x184` | pointers to the node, node-geometry, branch and branch-simulation arrays and to the card types: base plus the array's offset |
| `+0x2C` `+0x38` `+0x230` `+0x234` `+0x238` `+0x23C` `+0x24C` `+0x250` `+0x254` | the same for the card, modelled-leaf pointer table, and the render, location and simulation arrays; `0` when the array has no entries |
| `+0x28` | leaf-card count: the sum of the node records' card counts |
| `+0x30` | vertex count of the finest level over all modelled leaves |
| `+0x34` | modelled-leaf count |
| `+0x3C` | bytes from the modelled-leaf pointer table to the card types; `+0x40` the greatest leaf-record size (`0` for both with no modelled leaves) |
| `+0x58` `+0x5C` | base plus `0x240` and `0x220` |
| `+0x60` | the species box: the foliage box at `+0xA8` grown over every node position |
| `+0xA8` | the foliage box, six `float`s. On a species with modelled leaves it is the box of their finest-level vertices; on the card trees it is authored |
| `+0xA4` | the branch box's greatest Z: close to the highest node Z, but nine files differ from it in the last bits, so it is a stored value |
| `+0x108` `+0x144` `+0x10C` `+0x140` | copies of `+0xFC`, `+0xFC`, `+0x100` and `+0xF8` |
| `+0x14C` | `0.75` in every file; `+0x21C` is `0xFFFFFFFF` |
| `+0x220` `+0x240` | node count; `+0x224` `+0x244` card count; `+0x228` modelled-leaf count; `+0x22C` `+0x248` the `+0x30` count |

Everything else — the lanes between `+0x00` and `+0x25C` neither this table nor
[levels of detail](#levels-of-detail) names — is either zero in every file or authored: a few small
integer lanes and runs of floats, among them eleven at `+0x150` that read as defaults, mostly `1.0`.

After the two blocks the arena is a bump allocator: each array is placed at the cursor and the cursor
rounded **up to 16**, bar two that the engine leaves tight against the next. In order:

| Array | Count | Stride | Padded |
|---|---|---|---|
| modelled-leaf pointer table | `+0x34` | 4 | yes |
| one record per modelled leaf | — | variable, see below | — |
| [card types](#card-types) | `+0x180` | `0x34` | yes |
| **branches** | `+0x1C` | `0x28` | yes |
| branch-simulation array | `+0x1C` | `0x2C` | yes |
| **node records** | `+0x10` | `0x4C` | yes |
| **node geometry** | `+0x10` | `0x20` | **no** |
| **leaf cards** | `+0x28` | `0x5C` | yes |
| per-node `u16` list | `u16` at node record `+0x2E` | 2 | once, after all nodes |
| node dynamic records, the simulation's template | `+0x10` | `0x48` | yes |
| leaf-card dynamic records, the template | `+0x28` | `0x18` | yes |
| modelled-leaf vertex simulation rows | render block `+0x0C` | `0x54` | yes |
| one row per modelled leaf | render block `+0x08` | 4 | yes |
| **node poses** | `+0x10` | `0x20` | **no** |
| **leaf-card poses** | `+0x28` | `0x20` | **no** |
| modelled-leaf render vertices | render block `+0x0C` | `0x3C` | yes, and last |

That last array is a deinterleaved copy of the finest level of the modelled leaves, and it is the
only thing between the leaf-card poses and the end of the arena. So a correct walk always accounts
for the arena exactly — a useful integrity check on a format with no chunk tags.

### Branches

`0x28` bytes.

```
+0x00  i32   first node
+0x04  i32   segment count
+0x08  float 1.0 in 97% of branches
+0x0C  i32   the node it grows from, -1 for the trunk
+0x10  i32   0 to 7
+0x14  i32   ring section set of its tube, 0 to 4 in stock files
+0x18  i32   the last level of detail that draws its wood, -1 to 6
+0x1C  i32   on branch 0 the modelled-leaf count minus one, -1 on every other branch
+0x20  i32   reference axis of its tube, 0 to 6
+0x24  u8    set: the branch is neither swayed nor posed past its first node
```

`+0x14`, `+0x18` and `+0x20` shape the drawn tube (read in the server and in GOG `Dunia.dll`'s
static vertex builder at `0x103DAAE0`):

- A section set is a ring of 3, 4, 6, 8, 12 or 16 sides. Levels of detail 2 and 3 draw the set two
  places lower and 4 upward the set four places lower; a result below 0 becomes the set's remainder
  by 2.
- A branch is drawn at level `l` only while `l` is at most `+0x18`. The effect shows in game: thin
  twigs added to a species with 1 there lose their wood beyond the third value of the
  [wood ramp](#levels-of-detail), about 13 m on the acacia and 35 m on the big acacia, while their
  cards stay (seen in game, GOG v1.03).
  Where every branch but the trunk holds -1, the engine fills the lane from the first node's radius
  `r`: 5 above 0.10 m, 4 above 0.07, 3 above 0.04, 2 above 0.02, else 1, and the thin ones also lose
  2 from `+0x14`; the trunk gets 5.
- The reference axis is X, Y, Z, X+Y, Y+Z, X+Z or X+Y+Z, normalised; the trunk shader builds each
  ring from it and the node's direction.

The first node is the running sum of every earlier branch's segment count plus one, so a branch table
is its segment counts, its parents and its small authored lanes.

The branch-simulation array (`0x2C` per branch) beside it holds, at `+0x00`, the summed length of the
branch's nodes bar the tip, and at `+0x04` to `+0x28` ten wind `float`s (light stiffness through the
strong exponent, see [RealTree wind](../engine-internals/realtree-wind.md)). The sum is within 1e-4 of
the node lengths, not bit-equal, so it is a stored value.

The run is **inclusive at both ends**: a branch owns nodes `first` through `first + count`. Across
all 104 files the branches partition the node list exactly, with no node in two branches and none
left out. A node record's `i16` at `+0x34` names the branch that owns it (every node of the 77 card
trees), which is how the [sway step](../engine-internals/realtree-wind.md) finds a parent branch from
the node it grows from. The byte at `+0x24` is set only in jungle and cliff plants: the vines, the
cliff lianas and roots, and a few branches of the jungle canopy, the second jungle fig and the
second jungle ebony.

Branch 0 is the trunk, and in most savannah species it runs on through the crown as its leader to a
leafy top: the big acacia's goes from 1.4 m thick at the ground to 6 cm, 15.5 m up and 7 m out, and
the jackalberry's ends at 14.8 m of its 16.4. A few trunks start on a thin stub node below the
ground, 0 to 10 cm against 25 to 30 cm at the next node (the jackalberry, the dead jackalberry). The
second baobab's trunk branch has no thickness at all and is never swayed; its trunk is four branches
2 to 2.5 m thick standing on it. Roots are branches too, growing down from the trunk and never swayed
(the big jackalberry's seven, to 4 m below the pivot).

### Nodes

Position and direction come from the pose array, radius and length from the geometry array — the
split `RTxcSimulation::GetNodeInfoStatic` reads.

Pose, `0x20` bytes:

```
+0x00  float[3]  position
+0x0C  float     radius (the same value as below)
+0x10  float[3]  direction, unit length
```

Geometry, `0x20` bytes:

```
+0x08  float  radius
+0x0C  float  length
```

**Length is the distance to the next node along the branch** — within 1e-3 in every file — so a branch
is one continuous tube. On a branch's last node it is the tip extension instead.

The geometry record also holds the two angles of the direction at `+0x00` and `+0x04`
(`(sin a, sin b cos a, cos b cos a)`, which two nodes in the corpus do not follow) and a stored area
at `+0x14` of about pi times the radius squared times 1e10. `+0x10` is the node's mass, which the
sway step's gravity uses and an explosion's impulse is divided by; `+0x18`, about 1e-7, is the
inverse inertia the step multiplies the force by; `+0x1C` is zero (read in the server).

The node record, `0x4C` bytes, is mostly derived from the pose and the branch table:

```
+0x00  float[3]  position, a copy of the pose's
+0x0C  i32       descendants: later nodes of its branch, plus every node of each branch that
                 grows from it or from a later node of the branch, and theirs in turn
+0x10  float[7]  authored: texture coordinates and shading of the drawn tube, below
+0x2C  u16       parent node: the previous node of the branch, the node the branch grows from for
                 its first, 0xFFFF for the trunk
+0x2E  u16       number of branches growing from this node
+0x30  ptr       to this node's slice of the list of first nodes of those branches, 0 when empty
+0x34  u16       the branch that owns the node
+0x36  u16       number of leaf cards on the node
+0x38  i32       index of its first leaf card, the running sum of the counts before it; 0 with none
+0x44  i32       the modelled leaf growing from the node, on exactly the last two nodes of that
                 leaf's branch, -1 elsewhere
+0x48  float     0.2 to 1.0, the bark's detail-texture blend
```

The seven floats and `+0x48` go into the trunk's static vertices (read in GOG `Dunia.dll`,
`0x103DAAE0`). `+0x10` and `+0x14` are how many times each of two texture sets wraps around the
ring, `+0x18` and `+0x1C` their offsets around it, `+0x20` and `+0x24` their coordinates along the
branch, and `+0x28` the ambient occlusion. For corner `j` of a ring of `S` sides the first set is

```
u = (n10 * j / S + n18 - centre) * scale
v = (-n20 - centre) * scale
```

each clamped to -1..1 and stored as a signed 16-bit fraction, `centre` and `scale` being header
`+0x48` and `+0x4C`; the second set takes `+0x14`, `+0x1C`, `+0x24` and header `+0x50` and `+0x54`.
In the stock files each pair of header values is the centre and the reciprocal half-width of a window
that holds every coordinate of its set (read from stock data).

The lists behind the `+0x30` pointers follow the card array, one `u16` per child branch, in node
order and then branch order.

Coordinates are metres, **Z up**, and the trunk's first node usually sits slightly below the pivot so
the tree meets the ground.

### Leaf cards

`0x5C` bytes, positioned by the leaf-card pose array (same `0x20` layout as a node pose).

```
+0x00  float     distance of the attach point along the owner node's direction
+0x04  u32       0 on 92% of cards
+0x08  float     card radius
+0x0C  float[3]  unit vector v1
+0x18  float[3]  unit vector v2
+0x24  float[3]  centre offset: the card's position from its attach point
+0x30  float[3]  corner offset from the card's position
+0x3C  float[3]  corner offset
+0x48  float[3]  corner offset
+0x54  u8        card type, an index into the card types
+0x55  u8        0 or 100; 100 keeps the card from turning to the camera (inferred)
+0x56  u8        level-of-detail class, 1 to 5
+0x57  u8        3 minus the byte at +0x58
+0x58  u8[3]     one of 8 combinations, the third byte 3 minus the second
```

The centre offset is the pose position minus the attach point, the owner node's position plus its
direction times `+0x00`, in single-precision arithmetic, which is bit-exact in every card. A
leaf-card dynamic record (`0x18` bytes) holds that attach point and then the pose position. The
pose's `+0x0C` is `1.0`; its `+0x10` and `+0x14` are two numbers between 0 and 1, which read as the
card's shade (inferred).

The corner offsets at `+0x30`, `+0x3C` and `+0x48` are the card radius long on all but 5 of the
20,107 shipped cards, the first two are at right angles, and `+0x48` is bit for bit the negation of
`+0x3C` on 17,119. On most cards `+0x30` lies a little off `v1` and `+0x3C` is `-radius * (v1 × v2)`.
The centre offset is exactly `radius * v1` on 14,975 cards, so there the card is attached at the end
of `v1` behind its centre, near the corner opposite `+0x30`. That fourth corner is not among the
three, and the file does not record which vertex takes which offset; the three bytes at `+0x58` look
like an ordering but are not confirmed as one (all read from stock data).

### Card types

The `0x34` rows at header `+0x180`, 1 to 6 to a species, are what a card's byte at `+0x54` picks
(read in the server's index-buffer fill and GOG `Dunia.dll`):

| Offset | Meaning |
|---|---|
| `+0x00` | `i32` 0 or 1, which way the card's triangles wind |
| `+0x04` | four `float` pairs, the texture coordinates of the four corners |
| `+0x24` | three `float`s that read as a tint, 0.502 neutral |
| `+0x30` | `i32`, -1 or 101 to 104, not decoded |

The four corners are those of a rectangle of the leaf atlas. `v` runs upward against the decoded
image. A card is a picture of a whole twig: every tile of `leaf_savannah_01_d` paints the twig's
stem from the corner of least `u` and `v` toward the opposite one, and the first opaque texel lies
0.8% to 3.7% of the card radius in from that corner, by tile and atlas (read from stock textures).

Species with no foliage still carry a placeholder: both euphorbia cacti have exactly one card, of
radius 0.03.

### Modelled leaves

The jungle plants (`hy_*`) replace cards with real meshes — the `RTxsHybridLeaf` of the runtime
classes. Each is one record:

```
+0x00  i32      size of the record with its levels' vertex and index blocks
+0x04  i32      the next record's size, 0 for the last
+0x08  i32      the first of the two nodes it grows from, the last but one of its branch
+0x0C  i32      the second, the branch's last node
+0x10  i32      a vertex of the finest level, as an index over all leaves' finest levels
+0x14  i32      a second one, in the same leaf's range
+0x18  i32      the index of the leaf's first finest-level vertex: the earlier leaves' vertex counts
+0x1C  char[12] a decimal number as text, 9 or 10 digits, shared by runs of leaves
+0x120 i32      detail level count: 2, 3 or 4, not always 3, and leaves of one species can differ
+0x124 ptr      to the level table
+0x128 i32      1 or 3; copied into a small array of its own
+0x12C float[7] the leaf's cloth parameters
+0x150 entry[]  one per level, 0x10 bytes each
```

Every other lane of the record is zero. The leaf's two nodes are always the last two of one branch,
and a branch carries at most one leaf.

Each entry:

```
+0x00  i32  vertex count
+0x04  ptr  to the vertex block
+0x08  i32  index count
+0x0C  ptr  to the index block
```

with the vertex block (padded) then the index block (padded) following the entry table, levels back
to back. Vertices are `0x94` bytes:

```
+0x00  float[3]  position, already in model space
+0x0C  float[3]  normal, unit length
+0x18  float[3]  four vectors, at +0x18, +0x24, +0x30 and +0x3C
+0x48  float[2]  UV
+0x50  float[3]  three more floats
+0x60  i32       neighbour count, 0 to 6
+0x64  i32[6]    neighbouring vertices, as indices over all leaves' finest levels, zero past the count
+0x7C  float[6]  rest distance to each, zero past the count
```

The rest is the leaf's own cloth simulation — which vertices it is pinned to and how far from each it
hangs. The rest distance is not the distance between the two vertices' positions. Indices are `u16`
triangle lists.

Three arrays follow from the finest level of every leaf, in leaf order: a `0x54`-byte simulation row
per vertex (its position repeated at `+0x18`, `+0x24` and `+0x3C`, and a stored small offset at
`+0x0C`), a four-byte row per leaf holding the record's `+0x128`, and the render vertices at the end of
the arena (`0x3C` bytes: the position twice, the normal, the vector at `+0x24`, a zero, the U and one
minus V, copied from the vertex).

## Levels of detail

The header holds the distances at which a species drops detail, and each branch and card says how
far it lasts (read in the server; the card equations also in GOG `Dunia.dll`, `0x10461030`).

| Header | Content |
|---|---|
| `+0x188` | ramp of the branches' wood, seven `float`s, the first 0, the last often `FLT_MAX` |
| `+0x1A4` `+0x1A8` | from node index `+0x1A4` upward, the trunk branch's wood is drawn only to level `+0x1A8` |
| `+0x1AC` | ramp of the leaf cards, seven `float`s, the last at `+0x1C4` |
| `+0x1E8` `+0x1EC` `+0x1F0` | class 5 cards: the distance where they start to grow, the length over which they do, the end scale |
| `+0x1F8` to `+0x20C` | ramp of the modelled leaves |

A branch is drawn at level `l` while `l` is at most its `+0x18`; the acacia's wood ramp starts
0, 5, 13, 20 m and the big acacia's 0, 20, 35, 70 m. A card is drawn at level `l` while `l` is at
most its class, and a class 5 card at every level. A card of class 1 to 4 fades by shrinking about
its own centre, from full size to nothing between two steps of the card ramp: class 1 between the
second and third values (13 and 40 m on the acacia), class 4 between the fifth and sixth. A class 5
card grows instead. A shrinking card therefore pulls its stem corner off the twig, by `(1 - s)`
times the radius at scale `s`.

## Limits of the format

The engine's index widths bound what a written species can hold (read in the server): 65,534 nodes,
65,535 branches, 32,767 cards on a node and 16,384 cards in all, four vertices a card under 16-bit
indices. The trunk's static vertices, `(sides + 1) × (segments + 1)` summed over the branches, are
indexed in 16 bits too (stock largest 3,117). A branch's section set is 0 to 5, a card's type is
below the card-type count and its class 1 to 5. A modelled leaf takes the last two nodes of its
branch, one leaf a branch; stock files hold at most 15.

## Materials

Immediately after the arena, and the only part of the file that is not a memory image:

```
i32  count
  i32   slot
  i32   path length
  char  path[length]   (not NUL-terminated)
```

The slots are the argument order of `RTxcSkeleton::InitLOD`, which sets each up guarded by the count
that draws with it:

| Slot | Draws |
|---|---|
| 0 | branches (bark) |
| 1 | leaf cards |
| 2 | modelled leaves |

The slots are also the three draws a tree makes at run time, each through its own family of vertex
shader and its own vertex streams: [RealTree drawing](../engine-internals/realtree-drawing.md).

Every file names exactly two: slot 0 plus slot 1, or slot 0 plus slot 2 — never both kinds of
foliage. That matches the geometry: a species has leaf cards or modelled leaves, never both.

The paths name a **`.mlm`**, which ships in no archive. The material that does ship is the `.xbm` of
the same stem — `graphics\_materials\smaingot-M-2007100145957056.mlm` resolves to
`graphics\_materials\smaingot-m-2007100145957056.xbm`. The payload references other assets as plain
strings rather than as the path hashes the rest of the engine keys on, so a hash scan finds nothing.

## Placement

`.rtx` names a species, not a location. Placement lives in the per-sector landmark
files, under a `CCollectionComponent`'s `VegetationZoneData`, and a `.rtx` is referenced there the
same way a mesh is — by the CRC32 of its own path. See
[Retail campaign vegetation lives in the landmark files](../engine-internals/terrain-and-vegetation.md#retail-campaign-vegetation-lives-in-the-landmark-files)
and [Resource ids are path hashes](../engine-internals/terrain-and-vegetation.md#resource-ids-are-path-hashes-and-most-of-the-scatter-is-grass).

RealTree is the smaller half of that scatter: 80 distinct `.rtx` resources against roughly 101,000
placed instances in `world1`, about 4% of the total. Over both campaign worlds the vegetation zones
place 213,523 RealTrees of 86 species (read from stock data; trees placed one by one as entities are
not in that count). The other 96% resolves to ordinary `.xbg`. By
*species* it is nearly everything, though — `rt_tree_acacia`, `rt_tree_ficus_a`/`_b`,
`rt_tree_camphor`, `rt_saguaro_cactus_line_*`, `rt_bush_tamarix_*`, `hy_aloes_*`, `hy_banana_big` —
while the `.xbg` share is dominated by grass and by `terrain\rocks\desert\ter_desertrock*`.

## Impostor cards

Six meshes under `graphics\vegetation\jungle\realtrees\donotuse\` are camera-facing impostor cards:
`facingbush`, `facing_bush_large`, `facing_bush_palm`, `facingbush_savannah2`,
`facing_bush_large_savannah`, `facing_bush_savannah`. Despite the folder name the scatter does place
them in their own right.

Each is 12 vertices: a single quad (four triangles, normals along **−Y**) plus two ground-facing
triangles, spanning roughly 16 m wide and up to 15 m tall.

They are also the only meshes in the game that ask to be turned toward the viewer, and they say so in
their material rather than their name. Exactly **two of the 2,208 shipped `.xbm` materials** carry a
`Billboard` property — `dboivin-m-2008041150042062` and `smaingot-m-2008042358745658` — and between
them they cover those six meshes and nothing else. A renderer that ignores it draws a tree card
edge-on.

## Reading one

JackAll parses `.rtx` and tessellates the skeleton into triangles, which is how the map editor's
vegetation layer draws real species rather than stand-ins —
`tools/JackAll/src/JackAll.Tools/Rtx/`. Sizes come out where they should: a kapok at 46 m, a saguaro
at 5.2 m, an aloe at 1.3 m.

## Writing one

`jackall-cli rtx export <file.rtx> -o <pack>` writes an editable pack folder, `tree.json` plus
`section-b.bin` where the file has a Havok blob, and `jackall-cli rtx build <pack> -o <file.rtx>`
builds the file again. The pack holds only authored values: no pointers, no counts, no copies. Build
lays the arena out in the order above, rounds every array as above and recomputes everything the
tables give a rule for, so all 104 shipped files come back from their packs byte for byte.

A pack is the branches with their nodes, each node with its leaf cards, and the modelled leaves with
their levels; the leaf names the branch it grows from. The header lanes it keeps are the ones no rule
reaches, and the base address the saved pointers were relative to, which any 16-aligned value replaces
in a new file. These lanes are stored although they look computable, because the arithmetic that
produced them is not reproduced bit for bit: a node's area at `+0x14` and angles, direction and length;
a branch's summed length; the header's highest-Z lane at `+0xA4`; and the corner offset at `+0x48`.

