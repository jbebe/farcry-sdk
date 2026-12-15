# FC3 RealTree simulation vs FC2 (research, FC3.dll retail DX9, no symbols)

Confidence marks: [DEC] read from decompile/disassembly, not run; [DATA] measured in shipped files; [INF] inferred; [OPEN] not settled.
All addresses are FC3.dll image base 0x10000000. Renamed in Ghidra (saved): RealtreeUpdate_JobFunc, RT_StepTree_Coupled,
RT_SimulateNodes_Coupled / _Simple / _PositionSpring, RT_RebuildNodes, RT_SimulateHybridLeaves, RT_SimulateLeafCards, RT_SimulateChains,
RTWind_Update / _SetForce / _RetuneFromForce, RT_InstanceUpdate_WindAndState, RTX_LoadResource, RTX_SetSkeletalPointer.

## Verdict in one paragraph
FC3's tree step is NOT the FC2 step. It is a rewrite that keeps FC2's skeleton (branches, nodes, per-frame CPU step then CPU rebuild of
a dynamic vertex stream, same `RealtreeUpdate` job, same SetWindForce/Bypass idea) but changes the physics: a 3D torque
(lever x wind) instead of the projected two-force form, no per-branch noise pool or -0.4 cut-out, no light/strong blend, child-to-parent
spring reaction, a per-tree wind object with its own noise for flagged species, a steady-wind floor of 25 % of the force in strong wind,
and a per-vertex spring for modelled leaves. It is better than FC2 on flaws (b), (c), (d) and partly (a); it keeps the two-angle posing
(so horizontal-branch yaw is still lost), the card leaves, and the CPU stream. The trunk-shader `TrunkStencil` is NOT a per-branch wind
bend (see Q5): the frame-time win the first pass hoped for does not exist.

## Q1. Where the functions are, and is the step still CPU per branch
- Job descriptor "RealtreeUpdate" string 0x114c7df4; job function table entry at 0x114c7d4c -> `RealtreeUpdate_JobFunc` 0x1045b015 [DEC].
  It packs the instance's arrays into a stack struct and calls `RT_StepTree_Coupled` 0x1045af13 (via 0x1045afec) when the species' flag is non-zero,
  else the legacy path 0x1045afc3 -> 0x1045ae1f (`RT_SimulateNodes_PositionSpring` 0x10454e9e).
  ```
  if (*piVar2 == 0) FUN_1045afc3(); else FUN_1045afec(&local_5c);   // 0x1045b015
  ```
- `RT_StepTree_Coupled` 0x1045af13: mode at tree block +0x484: 0 -> `RT_SimulateNodes_Simple` 0x104564d3, else -> `RT_SimulateNodes_Coupled` 0x104567bc;
  then if block+0x47c>0 a collision/stencil pass (0x1045a362); then `RT_RebuildNodes` 0x10457c6c; mode 2/3 extras (0x1045321d, 0x10452fa7);
  then `RT_SimulateLeafCards` 0x10458ca6 (card leaves) and `RT_SimulateHybridLeaves` 0x10458e1b (modelled leaves) [DEC].
- All of it is CPU, per branch (branches walked last to first, stride 0x28), per node (stride 0x30 dynamic record). [DEC]
- Which species run which solver [DATA]: the first dword of the arena at +0x220 of each .rtx is the flag. 68 of 72 shipped FC3 .rtx have flag 1 (coupled solver);
  4 have 0 (rt_kawau_bush_a, rt_koa_c, rt_mangrove_b, rt_sugarcane_a) and use the position-spring variant (wind*0.5*K*branch-gain applied to a node position spring).
  The per-tree mode at block+0x484 (0 simple, 1/2 coupled, 3 none) comes from `*(ctx+0x528)`; which species get which is [OPEN].
- FC2 addresses (Dunia Steam) 0x10485110/0x10484BB0/0x104814C0 have no byte-for-byte counterpart: FC3 constants differ (no 7.5e6, no -0.4f,
  no 4.25f*f-260 anywhere in FC3.dll; searched), so find_similar by constants cannot work.

## Q2. The spring and the pose
Force law (coupled solver, 0x104567bc, pass 2) [DEC]: per node, with lever l = dir*length (dir from the node's dynamic record +0x24) and
wind w (tree block +0x424, rotated by -yaw about Z by 0x1011ebea) times the tree's wind scale (block +0x438):
```
torque.x = (wz*ly - wy*lz) * s * gain_branch       // (l x w), exactly
torque.y = (wx*lz - wz*lx) * s * gain_branch
torque.z = (wy*lx - wx*ly) * s * gain_branch
acc_i    = ( torque_i + reaction_i - K*angle_i - damp*vel_i ) / mass
vel     += dt*acc;  angle += dt*vel;  vel *= (1 - c*dt)        // linear damping, not damping^dt
```
(`gain_branch` = float at +0x10 of the branch's 0x2C numbers; branch skipped when its +4 is negative.)
So the FC2 force projection `Fa = Fx - dx*Fz` is gone; the force is a true torque. A branch along the wind gets zero torque, one across it gets full torque. There is no
gravity term at all (no 7.5e6, no node weight): the rest pose is baked into the file (node rest angles), so a branch no longer sags to a stiffness-set equilibrium.

State is three components per node (p0, p1, p2, about x, y, z) and three velocities. Pose (`RT_RebuildNodes` 0x10457c6c) [DEC]:
```
A = rest0 + p0 + acc0 ;  B = rest1 + p1 + acc1            // acc = sum of the chain's earlier nodes, all three components accumulate
dir = ( sin B * cos A,  -sin A,  cos B * cos A )           // call order 0x10e6e1d0=cosf, 0x10e6e1ca=sinf
```
Still two Euler angles for the centreline. The third component p2 (about z) accumulates along the chain but only feeds the node's
orientation frame (the new `RealTreeNodeAxis` vertex stream, via 0x10452e62 and a 10-bit-style pack 0x10452c36), not the direction.
Consequence [INF from the two listings]: wind torque about z (what a horizontal wind exerts on a branch lying near the horizontal) lands in p2 and does not swing the branch.
Upright and steep branches (torque about x,y) respond correctly; a branch pointing along x or y still cannot swing sideways in the horizontal wind. The 3D force law is a real fix;
the pose singularity is not. FC2's "which way a branch points decides its answer" becomes "how upright it is decides its answer".
Also new: pass 0 pushes each node's spring reaction (K*child angle) and a 10000-scaled term onto its parent node, so a crown's deflection loads the trunk; FC2 only passed hit loads.
Pass 1 is a per-node point-mass spring on a second 0x24-stride array (k = len*2000, 10000 above 5 m, damping 0.1, vel*0.9 per step): a secondary tip point used for the 3D position integrate (what it feeds is [OPEN]).

## Q3. Gusts, lean, blend, cut-out
In the step: none of FC2's per-branch machinery. No noise pool at +0x0 of the job, no `pool[i] < -0.4` test, no t = clamp((|w|-50)/200) blend, no `|g0|` read.
The branch gets one gain (+0x10 of its numbers) and the tree one wind vector. So (c) and (d) are removed, not repaired. [DEC] (-0.4f exists once in FC3.dll at 0x114f1cd0, unrelated.)
The wind vector is made per tree by `RT_InstanceUpdate_WindAndState` 0x1045d851:
```
if (ctx+0x504 == 0)  wind = *shared_wind_ptr;                 // manager wind, same for every tree
else { RTWind_SetForce(...); RTWind_Update(dt); wind = obj+0x5c..0x64; }   // per-tree wind object
```
The per-tree object (0x84 bytes, built in the instance constructor `0x1045ec29` when the species' meta entry has the IndividualWindSetting short at +0x28 non-zero, min/max frequency from the
meta's iWindMinFrequency/iWindMaxFrequency at +0x2A/+0x2C) has its own fractal noise state (`0x10478ed8`: time, octaves, lacunarity 2x, persistence, optional |x| at +0x21), so trees of those species
do not share one gust phase. Which species carry the flag is data in the meta library [OPEN]. Trees without it still share one wind (same lockstep as FC2).
Vector (0x10474773) [DEC]:
```
v = ( cos d, sin d, rand()*2*0.1 ) * (enable ? amp : 0) * ramp * force      // z jitter = new rand() every frame, +-0.1
if |v| > force:  v = v/|v| * force
elif |v| < force * m:  v = v/|v| * force * m                              // m = obj+0x7c
```
`RTWind_RetuneFromForce` 0x10474492 lerps six parameters between force 25 and force 100 (force is capped at 100, FC2 capped at 250 after a remap):
start (25) = [2.0, 3.0, 0.25, 0.0, 1.0, 0.0], end (100) = [2.0, 3.0, 2.0, 0.0, 0.75, 0.25] (tables 0x116f2f9c / 0x116f2fb4).
m (the floor) goes 0 -> 0.25: in a strong wind the vector never falls below a quarter of the force, i.e. a steady lean exists, but only above force 25 and growing to 25 % at 100; in a light wind the
force still swings 0..1x. The meaning of the other five parameters (they seed the noise object's frequency/persistence slots) is [OPEN].
`rand()` z jitter is a per-frame white noise: it makes a high-frequency shiver of the vertical component (torque about x,y for upright branches).

## Q4. Leaves
- Card leaves (`RT_SimulateLeafCards` 0x10458ca6): same as FC2: card pos = node pos + fixed offset along node dir * growth. No own motion. [DEC]
- Modelled (hybrid) leaves (`RT_SimulateHybridLeaves` 0x10458e1b): per-vertex 3D spring with its own mass (+0x140), stiffness (+0x138), wind coefficient (+0x144), damping (+0x14c, gated by +0x150),
  dt hard-coded 0.033, force clamped to 100, wind taken from the same tree vector (+0x424). Skinned back to a bone via the "RealTreeHybridLeaf*" streams. This is FC2's cloth leaf too in spirit;
  FC2 had it only where `Softbody` is on, FC3 config sets Softbody=1 in every profile. [DEC]
- Shader flutter: none (previous pass, `Realtree_Leaf` VS only orients cards by LeavesEquations).
- Extra: `RT_SimulateChains` 0x10453a20 (when block+0x480 set) is a Verlet chain for hanging parts (vines) with wind term, tapered by (i/n)^2+0.25. [DEC]

## Q5. Posing and TrunkStencil
- The dynamic vertex stream is still rebuilt on the CPU every step (`RT_RebuildNodes` writes position shorts, direction*32767 and a packed frame per node). Vertex declaration (0x1044affb)
  has streams RealTreeNodeUV, RealTreeNodeLODStencil, RealTreeNodeTxtBlendAndOcclusion, RealTreeNodeLoc, RealTreeNodeDir, RealTreeNodeAxis (new vs FC2: a packed orientation frame),
  plus RealTreeLeaf* and RealTreeHybridLeaf*. [DEC] So there is no GPU posing of the trunk from per-branch constants; the CPU stream cost stays.
- TrunkStencil: constant array of 56 float4 bound as `("TrunkStencil", *(x+0x1fc)+0x30, 0x38)` (0x1044b324). The source memory is the tree block at +0x30, whose layout is up to 5 records of 0xC0 bytes
  (count at block+0x3F0, type at +0xCC: 1, 2, 3/4) that `0x104551da` (type 1), `0x1045584e` (2), `0x10455d2b` (3/4) consume: they are capsule/shape colliders (player, vehicle, animal)
  that push the nodes out of their volume (and set the branch's numbers[+4] to -1 to freeze it). So `TrunkStencil` is collision stencil data the vertex shader uses to deform the trunk mesh near
  a collider, NOT wind-spring output. One entry = one collider shape record (0xC0 = 12 float4). [DEC for the CPU side; the shader's use of it from the previous pass is consistent but unverified numerically]. [OPEN: exact float4 layout]
- Frame time: no saving; FC3 has more CPU work (3 components, 4 sin/cos per node in the rebuild, hybrid-leaf springs).

## Q6. The 0x118 .rtx
Loader `RTX_LoadResource` 0x1044b409 (version check `== 0x118`, tree type `< 3`, 16-byte LOD entry table at +0x120: offset, size, hash, prefix size) and the pointer walk `RTX_SetSkeletalPointer` 0x1044ac4a [DEC]. Strides vs FC2:

| array | FC2 | FC3 |
|---|---|---|
| node record | 0x4C | 0x50 |
| node geometry | 0x20 (unpadded) | 0x24 (padded) |
| branches | 0x28 | 0x28 |
| per-branch numbers | 0x2C (11 floats) | 0x2C (11 floats) |
| leaf cards | 0x5C | 0x5C |
| new | | array at arena+0x140 (count*0x6C), arena+0x200 (count*0x1C), arena+0x208 (count*4) |
| header block | 0x20+0x20 | 0x30+0x20, first dword = solver flag (above) |

Per-branch numbers [DATA, 56 non-hybrid .rtx, 1214 branches]: the ten tuning floats are 1.0 in all but a few: slot 1 = -1 on 75 branches (frozen/unswayed, the same branches as slot 6),
slot 4 deviates on 350 (the gain, e.g. 0.62-0.94 on rt_dead_b), slot 6 on 75. FC2's file has real numbers there ([stiffness 6, mass 6, 0.1, gain 0.05, 2.5, 19, 2.3, 0.3, 8, 0.5] on every acacia branch).
So nothing is added per branch; FC3 moved the tuning to the 9-float node geometry (rest angles a, b, twist at +0/+4/+8; then radius, length at +0x10, and four values at +0x14..+0x20 that fall off with
height, e.g. koa_a node 0 = -8000, 8.0, 1.95e4, 7.39e4). The solver gates on `0 < node[+0x14]` yet the file stores it negative, so the loader/instance copy must rewrite it: [OPEN] how K, damping, mass
derive (not traced; needed before porting data). The branch record's +0x24 byte, a 0/1 flag in FC2, holds ids 25-34 in FC3 files (reinterpreted: [OPEN]).

## Q7. Config keys
FC3 `DefaultRealtreeConfig.xml` vs FC2's: only `LeavesRatio` and `ShadowLeavesRatio` are new; no wind or solver key. Simulation/Softbody/Fire/Destruction=1 in every profile (FC2 Low/Medium Simulation=0).
Wind lives elsewhere: per species meta `CRealtreeWindMetaSetting` (iWindMinFrequency, iWindMaxFrequency, IndividualWindSetting), `SRTWindEffect`, `CWindRegion`/`LocalWind`, `WindOverride`,
altitude pad (fAltitudeWindPadMaxValue, ...MinForWindPad, ...MaxForWindPad), render config `GrassWindFactor/Min/Max`, `RTSetWindForce` console command (bypass, <0 off), `RTSetDeltaTime`.

## Flaw table
| FC2 flaw | FC3 | note |
|---|---|---|
| (a) projected force, spreading branches answer by direction; branch along x cannot swing | partly fixed | true torque l x w removes the projection and the "which way it points" dependence; pose is still two Euler angles, so the z-torque of horizontal wind on near-horizontal branches goes to an unused twist. Upright/steep branches fine, flat ones still can't yaw. [DEC/INF] |
| (b) no steady lean; one |noise| shared by all trees; lockstep | partly fixed | per-tree wind object with own noise for species flagged IndividualWindSetting; steady floor m*force with m 0 at force<=25 rising to 0.25 at >=100; non-flagged trees and the manager wind are still shared; abs() option still exists. Extra per-frame rand z jitter |
| (c) blend t always 1 | fixed by removal | no blend; a single gain |
| (d) -0.4 cut-out drops wind per branch | fixed by removal | no noise pool in the step |
| (e) leaf cards have no motion | same for cards; fixed for modelled leaves | hybrid leaves have a per-vertex spring with own wind coefficient |
| (f) trunk is one branch | same (asset property, engine unchanged) | e.g. rt_koa_a trunk = branch 0, 11 segments of 162 nodes, 35 branches |
| extra | better | child spring reaction loads the parent; no gravity sag (rest pose baked) |

## Porting to FC2 (what each FC3 improvement would take)
1. 3D torque force law (flaw a, force half): replace the force assembly in FC2 `SimulateNodes` 0x10485110 (Fa/Fb from F = w*gain*gust + load + gravity) with `tau = (dir*len) x (w*gain)` mapped to the existing two angles
   as (dA, dB) = (tau.x, tau.y)-style components. FCSE hook or full replacement of the one function (~150 lines C++, the node stride 0x48/0x20/0x28/0x2C layout is documented in realtree-wind.md); no data change; no shader change.
   It would fix "which way a branch points", not the pose singularity. Risk: tuning (K, masses) were authored for FC2's force scale; a per-species gain scale would be needed. Size: small-medium.
2. Fix the pose singularity (flaw a, pose half): needs a quaternion or axis-angle direction in FC2's `RebuildNodes` 0x10484BB0 (rest dir + rotation vector) and keep the same stream format (short pos + short dir*32767). FC2's stream already
   carries only a direction, so no shader or stream change. ~200 lines, replaces both functions. Neither FC2 nor FC3 does this correctly, so this is new work, not a port. Medium.
3. Lean + per-tree phase (flaw b): in FC2 `SimulateNodes` replace the shared `|g0|` read at 0x104852CB by `mean + fluctuation*sin/noise(tree_id)` per tree (the tree block already has a per-tree place at +0x414). Data-only alternative: none. Small (~40 lines).
4. Remove the blend and the -0.4 cut-out (c, d): patch the pool draw and the t computation (replace the constants at 0x10F985D4/E8/EC or skip the branch). Tiny; a byte patch or a few lines in an FCSE hook. Result: calmer, no random per-branch dropouts.
5. Child load transmission: FC2 already has `load` slots; extend the post-branch step to add the child's spring reaction (K*deflection) to the parent. Small.
6. Hybrid-leaf spring: FC2 has its cloth leaf sim (0x104834F0, Softbody-gated); nothing to port except enabling Softbody on lower presets (data edit in `DefaultRealtreeConfig.xml`, tiny; costs CPU). Leaf cards stay immobile; a card flutter would need a vertex-shader edit on the leaf VS (new shader work, small-medium, FC3 does not have it either).
7. Do NOT port TrunkStencil / GPU trunk posing: it is collision deformation, needs the new vertex streams (Axis), per-vertex stencil ids and engine collider code. Large and not a wind fix.
Overall: FC3's simulation is a genuine improvement in 4 of 6 areas and "essentially the same" in leaf cards, trunk, rendering path. The cheapest high-value port is 3+4(+1): a replacement of FC2's step in an FCSE hook, no assets or shaders.

## Open
- Which species use the simple (mode 0) vs coupled (mode 1/2) solver and the position-spring variant in the engine's retail data (4 .rtx known, tree-mode source `*(ctx+0x528)`).
- Derivation of node K/damping/mass from the file's negative +0x14 value; the second 0x24-stride array's role (pass 1).
- What the five non-floor wind parameters (tables at 0x116f2f9c/b4) drive in the noise object, and which species have IndividualWindSetting.
- TrunkStencil float4 layout and the shader consumer's numbers (collision hypothesis, not verified in the shader).
- No run was made: everything is static reading; the horizontal-branch limitation in the pose is an inference from two listings and should be confirmed with one in-game or emulated trace before it is quoted as fact.
