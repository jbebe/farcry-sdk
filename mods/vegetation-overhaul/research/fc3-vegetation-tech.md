# Far Cry 3 vegetation, technical (wind, grass, LOD, burning)

Marks: [SH] disassembled FC3 DX9 shader, [STR] string/RTTI in FC3.dll (file read, not Ghidra; Ghidra's one xref for
WindSimParamsX landed in unanalysed code and was not pursued), [CFG] config file, [WEB] public source, [INF] inferred.
Artifacts: tmp/derived/fc3-shaders (asm/, names.tsv, fc3_strings_veg.txt, scripts/), tmp/derived/fc3-vegetation-config.
Public sources: none found for FC3 vegetation internals (two web searches; only generic Dunia 2 mentions, e.g.
https://giantbomb.com/wiki/Concepts/Dunia_Engine). Everything below is from the binaries and data.

## 1. What FC3 uses
- RealTree is still there [STR]: CRealtreeResource, CRealtreeConfig (`DefaultRealtreeConfig.xml`), CRealTreeDynamicSkeleton,
  CRealTreeSkeletalData, CRealTreeDestruction, CRealtreeFxManager, `RealtreeUpdate` job, RTSetWindForce console command
  ("Bypass the environment wind settings for Realtree" = FC2's BypassWindForce), CRealtreeWindMetaSetting (iWindMin/MaxFrequency,
  IndividualWindSetting), CFireRealtreeComponent. 72 `.rtx` ship in fc3_main.fat [CFG]: coconut, banana, mangrove, bamboo, ironwood,
  kawau, koa, hala, hibiscus, naupaka, dead trees, sugarcane, cannabis, seaweed, `hy_*` plants. Header differs from FC2's (first u32 0x00042010).
- No SpeedTree: no SpeedTree string in FC3.dll [STR] (only a SpeedTree store article on FC4 fire turned up in search; not FC3).
- Three render paths [STR, render config]: `DisableRealtreesCluster`, `DisableRealtreesInstanced`, `DisableRealtreesNotInstanced`.
  Plus distant "vista" vegetation (CVistaGraphicClusterResource, `.vcs`).
- Shader families [SH]: (a) `Realtree_Trunk` (TrunkStencil table), (b) `Realtree_Leaf`/`BigLeaf` leaf cards (LeavesEquations/LeavesMorphFact),
  `RealTreeHybridLeaf*` attributes (hybrid leaf = mesh leaf skinned to a bone), (c) a shader family with global `WindSimParamsX/Y` and
  per-instance vertex-stream wind weights (names of the streams in the DLL: InstanceGrassWindParamsX/Y, InstanceGrassBurnInfo,
  InstanceTransformA-D, InstanceSinCosScaleTint, InstancePosition). That family I read as instanced grass/ground plants [INF, strong:
  stream names match the attribute usage 1:1].
- Low quality no longer turns tree simulation off: FC3 `DefaultRealtreeConfig.xml` has Simulation="1", Softbody="1", Fire="1",
  Destruction="1" in every profile; FC2's Low/Medium set Simulation=0 [CFG vs realtree-wind.md]. Same attribute schema otherwise
  (Budget*, LifeTime*, NbRotation*Trees, RegenSpeed, ScaleOutSpeed, LeavesRatio, ShadowLeavesRatio).

## 2. Wind model
Global [STR/CFG]: environment `WindDir` (degrees about Z) + `WindForce` (km/h-like, 0 to 600) -> RealTree manager (as FC2).
`CEnvironmentWind`, `CWindRegion` (local wind volumes, `LocalWind`), altitude pad (fAltitudeWindPadMax...), `WindOverride`,
`SRTWindEffect`. Render config [CFG]: GrassWindFactor 0.1714 (lerp 1 s), GrassWindMin 0.4, GrassWindMax 2, GrassMotionFrenquency 7 and 2: 3,
GrassMotionOnSlope 1.5, GrassMotionPerturbationSin1/2 0.1/0.3, ...Radius1/2 0.1.

Trees: the RealTree CPU spring skeleton is still the source of truth (not decompiled; assumed same lineage as FC2 [INF]). New is
how the result reaches the GPU:
- Trunk/branch VS [SH x06d8ad19]: a constant array `TrunkStencil[56]` (c69..c124) is indexed per vertex (`mova a0` from a vertex
  attribute dotted with a constant, i.e. a branch id). Each entry gives two coefficients that scale two tangent vectors built from the
  vertex's axis and normal (cross products), times vertex position along the branch (v0.w) times a distance fade. So the CPU
  writes a 2-axis deflection per branch into constants and the vertex shader bends the mesh by it, no dynamic vertex stream.
  [SH for the structure, INF for "CPU spring writes it"]. Also a distance-based factor `c130` fades the bend out with range.
- Leaf cards [SH x2f7eecb4]: position comes from a CPU-posed stream (v5 decompressed by CompressionParams), the shader only
  orients cards (camera-facing morph by LeavesEquations[6] curves indexed by a per-leaf id, distance via RealtreeDistanceScale) and
  shades (SSS/VegetationSSS). No sine flutter in the VS: card motion is the posed node, as FC2.
- Instanced "sim" family [SH x3e5983d2 / xfea987a9]:
```
pos   = v0 * c56.y + c56.x                         ; MeshDecompression
h     = pos.z * v5.w                               ; v5.w = per-vertex bend mask (vertex colour 2 alpha)
h    *= 1 + (1 - v10.x) * (BurnParams2.x - 1)      ; burn variant only: burnt instances move by BurnParams2.x
bend  = sat((1.4*h - 0.2) / c71.x)                 ; c71.x = object size; LINEAR in height, no power
wx    = dot(2*v7 - 1,            WindSimParamsX)   ; v7 = per-instance weights (texcoord3), 4 values
wy    = dot((2*v8.xy-1, 2*v7.zw-1), WindSimParamsY); v8 = texcoord6
pos.xy += bend * (wx, wy) * 1.5
pos    = rotZ(sincos from v6) * pos + instancePos(v4 * 5120/1024 quantised)
pos.z -= curvedHorizon(dist)                       ; c52 CurvedHorizonFactors
```
  So: WindSimParamsX/Y are two global float4 (a few shared oscillator states: the "sim"), every instance holds its own weights on
  them, and the displacement is a world-XY translation growing with height. The weights decide phase/response per instance, so
  neighbours do not move in lockstep [INF from the math; the values of the weights and how WindSimParams are produced are not read].
- Leaning downwind and holding it: nothing in the shaders proves it either way; the translation is signed (wx, wy) in world space, so a
  non-zero mean in WindSimParams would give a steady lean. Not verified.

## 3. Grass
- Drawn as instanced meshes `Mesh_Grass` (render-config quality tokens GRASSQUALITYCONSOLE/HIGH), `CGrassClusterComponent`, per-instance
  streams listed above (position quantised, sin/cos rotation, scale+tint, ambient colours, wind weights, burn info). `bLodDitheringEnable`.
  Global `GrassCylindricalBillboardMatrix` is in every shader's global block (billboard LOD for far grass) [SH/STR].
- Wind: the instanced family above (linear-in-height translation by dot(instance weights, global sim)).
- Player/vehicle bending: `CGrassDisplacementComponent`, `bBreaksGrass` (on entities), `CClusterBendData` [STR]. Mechanism not read.
- Burn on grass: per-instance `v10.x` (InstanceGrassBurnInfo) is the burn amount (1 = unburnt); VS outputs three saturated burn
  terms from it via BurnParams/2/3 (c65..c67), dampens the wind, and the pixel stage uses them [SH]. Net grass fire = CBurnableRegion/CFireManager
  grid state written into the instance stream; `CNetBurnableGrass` for MP [STR].

## 4. Fire on vegetation
- Same lineage as FC2: CFireManager, CBurnableRegion, CFireRealtreeComponent/ElementComponent/Node, SFireRealtree profiles
  (`firetreeRealtreeProfile_SP`, `RealtreeIgnitorProfiles`), data `firerealtree.lib` (per species profile: names like "Tree/Palm",
  "Tree/BigJungleTree" + floats, hashed fields not decoded), `firesettings_default.obj` (particle pools: fire_bush, fire_foliage_a,
  fire_ground_a/b/d, fire_object_*, fire_cyltree_a), `fTimeToBurnVegetation`, `fTimeToRegenerateVegetation`, `REALTREE_LEAF_FIRE` define,
  RTFx (Defoliant, Genesis, regeneration) [STR/CFG].
- Burning tree keeps its mesh: no burnt-variant swap strings. Trunk material has `BurntDiffuseTexture/Color/Tiling` and the descriptor
  says vertex colour GREEN = diffuse-2 mask, BLUE = burnt-texture mask [CFG realtreetrunk.xml]. Leaf cards carry a per-leaf burn value
  in vertex colour alpha (v4.w) turned into three saturated burn terms by BurnParams for the PS [SH x2f7eecb4]. FC2-style branch
  breakage/defoliation continues (RealTree_Network_Fire, Defoliant, BrokenBranch) [STR].
- Burn map: pixel shader `BurnNodes` (x d0e7140c) draws a radial disc splat: `a = sat(1 - |uv - c.xy| * c.z) * c.w`, into a target the
  ground/grass sampled through `BurnSampler` + `BurnNoiseSampler` (two noise octaves at 0.07/0.14 UV scale) and `BurnChannelSelect`;
  the diffuse is multiplied by `1 - mask * lerp(noise, 0.98, BurnParams.z)` [SH x a009d897, xd0e7140c].
- Spread logic is CPU (CFireManager/CBurnableRegion), same family as FC2's per-region fire [INF; mechanics not read].

## 5. LOD / cost
- Alpha test (texkill: 926 PS) with dithered LOD fade (`DitheringNoiseSampler`, `DitherSettings`, `AlphaFadeParams` in 90 VS);
  no alpha-to-coverage evidence in the DX9 shaders [SH].
- Config LOD [CFG/STR]: RealTreesLodScale, RealTreeLeafMinSize 0.04, HLeafMinSize 0.04, NodeMinSize 0.005 (projected sizes),
  RealTreeLeafShadowDistance, MinSizeShadowScale 3, occlusion meshes (near/far scale), RealTreeCapsMaxDistance 90-100 (physics capsules),
  reflection min LOD (leaf 3, trunk 4), vista clusters for far trees, UseRealTreeHD, per-pixel normals on leaf cards (optional).
- FC3 DX9 is deferred (GBufferT0..2 outputs, `ForceAlbedoOnlyDisableShadows`, spot/point light buffers) [SH]: vegetation PS write
  G-buffers (sqrt-encoded albedo, normal, material), not forward-lit colour.

## 6. Portability to FC2's DX9/SM3 engine
Shader-only (could be re-hosted if FC2 can feed the constants/streams):
- The instanced modal-weight wind (dot of per-instance weights with 2 global float4s, height-linear lever) and the burn-scaled wind:
  needs per-instance vertex attributes; FC2's static-mesh/grass instancing streams would have to carry them. FC2 grass is clustered
  (not the same layout), so the stream format is the blocker [INF].
- Distance fade of bending, curved horizon: trivial.
- The burn map splat shader and mask lerp: shader-only but needs a render target pass and a way to place splats (FC2 grass burns per tuft via its own state).
Needs engine systems FC2 lacks / cannot be added cheaply:
- `TrunkStencil[56]` branch-deflection constant array + per-vertex branch ids: needs a changed RealTree mesh layout and renderer; FC2 RealTree
  uses a CPU-rebuilt dynamic vertex stream with no per-branch constants.
- WindSimParams producer (the shared oscillator sim) and the per-instance weight assignment.
- Deferred renderer context (shaders write G-buffers) - FC2's VS outputs differ; only VS wind math is directly liftable.
Bottom line: the idea worth borrowing for FC2's known flaws is (1) a signed world-space wind vector with a non-zero mean applied as a
height-linear lever (steady lean) and (2) per-instance phase weights on shared oscillators (no lockstep). In FC2 these are CPU-side in
RTxcManager::SimulateNodes (force per branch in world frame instead of the two-angle form), not a shader port; FC3's GPU shader path
for trees is a different pipeline.

## Not settled
- Whether FC3 tree sim still uses one-angle-pair springs (not decompiled). - What produces WindSimParams (xref at 0x103329b5 is in
  unanalysed code). - Hashed fields of firerealtree.lib. - The trunk VS is read structurally, not numerically.
