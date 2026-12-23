---
sidebar_position: 15
---

# RealTree drawing — how a tree reaches the screen

:::info[Verified in a running game, and via reverse engineering]
The draws, buffers, vertex declarations, render states and constants are from a logged draw call
(seen in game, GOG v1.03, top preset, a test world of grass fields and placed trees). The vertex
inputs and the shaders' arithmetic are read from the retail shader bytecode. The renderer's classes
and the packet builder were read statically in GOG `Dunia.dll`.
:::

How a tree is simulated is in [RealTree wind](./realtree-wind.md) and what a species file holds is in
[`.rtx`](../file-formats/rtx.md). This page is the other half: what the renderer hands the GPU.

## The three families and their passes

A tree draws through three families of vertex shader, told apart by their bytecode
([the rules](../file-formats/shader-objects.md#the-tree-vertex-shaders-by-family)):

| Family | Part | Draws |
| --- | --- | --- |
| `RealtreeTrunk` | trunk and branches | skeleton tubes |
| `AAALeaf` | leaf cards | quads |
| `Mesh_BigLeaf` | modelled leaves | triangles |

Each is drawn in three passes: the depth prepass, the lit pass, and the shadow maps. Over a second in
the test world the trunk's depth and lit passes drew the same number of times (20,500 draws and
2,613,000 primitives for the trunks; 26,000 and 897,000 for the leaf cards; 500 and 22,500 for the
modelled leaves), and the shadow passes fewer (18,561 trunk draws, 24,061 leaf-card draws, 500
modelled-leaf draws). A tree's trunk takes shadow draws into the 6144×2048 cascade target (a `NULL`
format) and into a 512×512 `R5G6B5` target, the ambient shadow; its depth draws go to an `A8R8G8B8`
target and its lit draws, at the top preset, to an `A16B16G16R16F` one. Where the passes sit in the
frame is [the world's passes](./presentation-and-input.md#the-worlds-passes-in-order).

| Draw | Depth test | Blend | Cull | Alpha test |
| --- | --- | --- | --- | --- |
| Trunk, depth | `LESSEQUAL`, write | off | counter-clockwise | off |
| Trunk, first lit pass | `LESSEQUAL`, no write | off | counter-clockwise | off |
| Trunk, an additive light | `EQUAL`, no write | `ONE` / `ONE` | counter-clockwise | off |
| Leaf cards | `EQUAL`, no write | off, or `ONE` / `ONE` for a light | none | off |
| Depth and shadow, leaf cards | `LESSEQUAL`, write | off | none | on, reference 64 |
| Depth and shadow, modelled leaves | `LESSEQUAL`, write | off | none | on, reference 128 |

A leaf is therefore lit only where the depth pass drew it; the trunk's first lit pass is not held to
that.

## The vertex streams

Every tree draw declares a static stream 0 and a dynamic stream 1, and a draw of copies a third, an
instance stream. The element types and usages as the draws declare them:

```
Trunk   s0 (32 bytes)  +0 SHORT4 TEXCOORD0   +8 FLOAT4 FOG0   +24 D3DCOLOR PSIZE0   +28 SHORT2N TEXCOORD6
        s1 (16 bytes)  +0 SHORT4N POSITION0   +8 SHORT4N NORMAL0

Leaf    s0 (16 bytes)  +0 D3DCOLOR PSIZE0   +4 D3DCOLOR FOG0   +8 FLOAT1 TEXCOORD0   +12 D3DCOLOR NORMAL0
cards   s1 (12 bytes)  +0 SHORT4N POSITION0   +8 D3DCOLOR COLOR0

Modelled  s0 (48 bytes)  +0 FLOAT4 BLENDWEIGHT0   +16 D3DCOLOR BLENDINDICES0   +20 TEXCOORD0
leaves                   +24 COLOR0   +28 FOG0   +32 NORMAL0   +36 PSIZE0   +40 TEXCOORD1
                         +44 TEXCOORD6   (all D3DCOLOR)
          s1 (12 bytes)  +0 SHORT4N POSITION0   +8 SHORT2N COLOR1

Copies    s2 (32 bytes)  +0 FLOAT3 TEXCOORD2   +12 SHORT2N TEXCOORD3   +16 FLOAT2 TEXCOORD7
(trunk,                  +24 D3DCOLOR TEXCOORD4   +28 D3DCOLOR TEXCOORD5
leaf cards)
```

The trunk's and the cards' stream 1 is the tree's dynamic stream: the 16-byte node entry and the
12-byte card entry that [the wind job writes](./realtree-wind.md#the-jobs-streams-and-the-tree-block).
Many trees' dynamic streams lie in one buffer at different byte offsets (the first draws logged
shared five buffers); stream 0 is a buffer of its own for each part of each species, drawn from
offset 0. Reading what the elements mean from the shader arithmetic:

- **Trunk.** `POSITION0` is a node's posed position, `v · scale + offset` with `RTCompressionParams`
  at `c130`, and its `w` the radius times `c130.z`. `NORMAL0` is the node's direction (the tube's
  axis) and its `w` the burn of the bark. `FOG0` holds an index into the 56-entry ring table at `c71`
  (a corner's cosine and sine, and its morph) and, in `w`, the vertex's LOD level. `PSIZE0` is a
  reference axis: the right vector is the cross product of the direction and the axis, and the up
  vector that of the direction and the right. A ring vertex is placed at the node's position plus the
  morphed radius along `up × stencil.y + right × stencil.x`, and its normal is that offset. `TEXCOORD6`
  carries the tree's ambient occlusion in `x` and the detail-texture blend in `y`. `TEXCOORD0` holds
  two sets of texture coordinates. The stream is built from the species' [`.rtx`](../file-formats/rtx.md#branches)
  by the function at GOG `0x103DAAE0`, and the LOD level in `FOG0` is the branch's last level less
  0.1.
- **Cards.** `POSITION0` is the card's centre, node-fixed, compressed with the tree's own scale and
  offset, and its `w` the regrowth scale. A card's four corners come from `PSIZE0` (the corner's
  signs and the uv) and `FOG0` (a unit direction from the centre to the vertex, and in its `w` the
  index of one of six distance-scaling equations at `c71` to `c76`), with `TEXCOORD0` the centre-to-
  vertex distance. `COLOR0` carries the tree's occlusion terms and, in `w`, the leaf's burn life. No
  card vertex shader reads `NORMAL0`.
- **Copies.** `TEXCOORD2` is a tree's position and `TEXCOORD3` the sine and cosine of its yaw;
  `TEXCOORD4` and `TEXCOORD5` are ambient colours the lit passes use.
- **Modelled leaves.** Only the declaration was read; the elements' meanings are not decoded. The
  vertex shaders of the rigid and the softbody variants differ in what they take from `BLENDWEIGHT0`.

A card's centre does not move with the camera, and everything distance does to it is taken about that
centre, at the tree's own distance, not the card's:

- Its size is one of the equations: the distance clamped to a start and an end, times a slope, plus a
  term, times the regrowth scale. A card that fades shrinks toward its centre, and a card of
  [class 5](../file-formats/rtx.md#levels-of-detail) grows.
- The farther the tree, the more the card turns from its stored corners to a diamond facing the
  camera (`LeavesMorphFact`), unless the equation index says not to.

A card is lit per vertex, in the vertex shader. Its normal is the direction from the species'
`BoundingSphere` centre to the vertex, with the normalised Z held to at least 0.6, so the crown is
shaded as one rounded body whichever way a card lies. The card shaders' registers differ from one
permutation to another.

The trunk's constants: `c0` to `c3` the view-rotation-projection, `c45` the camera position and
distance scale, `c47` the view point, `c60` the curved-horizon factors, `c71` and on the ring table,
`c127` to `c129` the world matrix, `c130` the compression, `c131` the morph switch, `c133` the distance
factors and `c134` the level of detail. The lit passes add `c48` to `c52` for fog, `c58` and the lights
from `c135`. The names are the prototype's identifiers matched to the binding table's CRC-32s; the
registers are read from the bytecode.

## Placing a tree

Every tree draw has its tree's world matrix in constants, the trunk's at `c127` to `c129` and the leaf
cards' at `c77` to `c79`: three `float4`, each a row of a rotation about the vertical axis by the
tree's own yaw with the tree's placed position in `w`.

```
c127 = ( cos,  sin, 0, x )     c77 = (cos, sin, 0, x)
c128 = (-sin,  cos, 0, y )     c78 = (-sin, cos, 0, y)
c129 = (   0,    0, 1, z )     c79 = (0, 0, 1, z)
```

The values matched the test world's placed trees: a tree placed at `(70, 150, 16.0625)` drew with
`c127 = (0.41054, 0.911843, 0, 70)`, `c128 = (-0.911843, 0.41054, 0, 150)` and
`c129 = (0, 0, 1, 16.0625)`, in the depth pass and the lit pass and for its leaf cards. In the depth
pass `c80`, the cards' compression, held the same values as that tree's trunk `c130`. The turn is
the placed tree's own, kept in hundredths of a degree in the
[cluster's lists](./terrain-and-vegetation.md#one-tuft).

## Levels of detail and pieces

A tree's trunk, or its cards, is more than one draw. The draws of one tree share the same stream 0
buffer and the same stream 1 offset and differ in their index buffer and primitive count, always
drawn from the buffer's first index. One trunk drew 312 primitives in one depth draw and 60 in
another over the same vertex buffers; another drew 114 and 654. Each level of detail, and each piece,
is an index buffer of its own over the part's vertex buffer, so a draw is named by the pair of its
stream 0 buffer and its index buffer, and a tree by the offset of its stream 1 in its dynamic buffer
together with the matrix above. What each level keeps is in the species file: a branch names the last
level that draws its wood and a card its class, against [distance ramps in the
header](../file-formats/rtx.md#levels-of-detail).

## Single and instanced trees

Both kinds of draw occur. A single tree's draw binds two streams. A draw of copies declares the third
and repeats streams 0 and 1 by the number of copies (the first such draws logged repeated them 2, 3
and 4 times). The renderer chooses at the packet: `CRealTreeRenderer::CreateInstancingRenderJobs`
(GOG `0x1038C450`) builds a batch for more than one instance of a species, and the configuration
holds `DisableRealtreesCluster`, `Instanced` and `NotInstanced` switches; which draws came from a
cluster was not told apart.

## How the pose reaches the GPU

(Read statically in GOG `Dunia.dll`.) The wind job's output is not GPU memory. `RegisterStreams`
(`0x10472480`) only registers pointers in the job's stream table; the node vertex stream (`0x10`
bytes a node), card stream (`0xC` a card) and hybrid-leaf stream (`0x20`) lie in the simulation's
stream block at `sim+0x4AC`, whose `+0x1C`, `+0x20` and `+0x24` point to them. That block is a plain
`malloc` of `0x30` plus the streams (`0x10461A60`), filled from the species' template (create
`0x10461AF0`, restore `0x10461B50`): persistent system memory the simulation owns, holding its state
between frames. A step writes it in place.

The copy to the GPU belongs to the draw. `CRealTreeRenderNode::UpdateDynamicStream` (`0x103DB0A0`;
variants for hybrid leaves, softbody and leaves, job sibling `0x103DD880`) runs for every tree drawn,
every frame. It allocates `nodeCount · 0x10` bytes from a dynamic vertex buffer with `0x10373060`
(storing the buffer at `renderNode+0x210` and the byte offset at `+0x214`) and schedules a job that
copies the simulation block's node stream into that region, whether or not the simulation was stepped
that frame. The allocator is a bump allocator over a locked buffer, locking with
`D3DLOCK_DISCARD` (`0x2000`) when the buffer offset is 0 and `D3DLOCK_NOOVERWRITE` (`0x1000`)
otherwise, so each frame's region is written fresh and nothing relies on its old contents. A tree's
stream 1 offset therefore moves from frame to frame (inferred), and a simulation that is not stepped
still draws, with the pose it last had ([who steps a
simulation](./realtree-wind.md#who-steps-a-simulation)).

## From the renderer to the draw

A draw packet is built at GOG `0x10388A70` (read statically) by a `CRealTreeRenderer`; the packet's
`+0x78` holds the part, 0 for the trunk, 1 for the leaf cards, 2 for the modelled leaves, and
`+0x7C & 0xF` the level of detail. It adds the shader option `REALTREE_TRUNK`, for a leaf
`REALTREE_LEAF_FIRE` when the material's flag is set, and for modelled leaves
`REALTREE_HYBRID_LEAF`, with `REALTREE_SOFTBODY` at the two nearest levels when the configuration's
byte at `+0x30F` is set. Its submit wrapper, GOG `0x103881E0`, drops a packet whose distance squared
passes the square of the value at `+0x6A8` of the configuration. Every draw goes on to the device
through the draw methods of
[the engine's D3D9 device class](./presentation-and-input.md#the-engines-draws-and-pass-ends-before-direct3d).
