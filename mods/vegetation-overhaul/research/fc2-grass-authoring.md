# Authoring new FC2 grass meshes: what the file holds, what our tools do, what a proof built

Marks: [decoded] read from a file in tmp/gamefiles; [round trip] a JackAll export, edit and build I ran; [source] JackAll or BlenderFC2 source code; [docs] a docs page; [shader] grass.fx or the prototype `mesh_grass.fx`; [inferred]; [open] not settled cheaply.
Made 2026-12-15. No game launch, no deploy, no repo source edited. Proof files: tmp/derived/fc2-grass-authoring/ (`SOURCE.txt`, `scripts/gen_patch.py`, `scripts/verify_patch.py`, `out/`). The census this builds on is `fc2-grass.md` (same folder).

## 0. Bottom line

- A new grass `.xbg` with six LODs, our own geometry, UVs and vertex colour can be built today by a script that writes the `.fc2model` mesh JSON and runs `jackall-cli fc2model extract`. The proof (480 blades, 2,400 verts / 1,440 tris at LOD0, six LODs) built to a 93,636-byte `.xbg` at the retail path and JackAll decoded it back with every field intact. [round trip]
- **The grass mesh has no windX/windY, no normal, no tangent.** Its vertex is 16 bytes: int16 position, short2 UV0, BGRA colour, flags `0x008A`, on every savannah grass mesh. windX (TEXCOORD3) and windY (TEXCOORD6) are float4 inputs of the *instance* stream (the tuft), like `clump` (TEXCOORD2) and `clumpColour`; per-blade wind data has to ride in the vertex colour (RGB is free: retail is constant 0.5 grey) or a second UV set. [decoded, shader]
- **The retail instance stream carries no turn.** The tuft's stored yaw is not an input of the grass vertex shader (`grass.fx` `Vertex`, and the prototype's `SGrassInstanceData` has position, colour, scale, wind, ambient, a bend rotation matrix and a normal, no yaw); the whole clump is turned to the camera heading by `GrassCylindricalBillboardMatrix`. The plan's "each tuft's stored turn" therefore needs either a hash of the clump position in our vertex shader or a hook where the engine fills the instance buffer. [decoded, shader; open: whether windY.zw or any lane could carry it, they carry the bend rotation in the prototype]
- **JackAll's writer does not enforce the format ceilings.** 7,400 blades (22,200 triangles in one cluster) and 20,000 blades (100,000 vertices) both built without a word and the second one comes back with a wrapped vertex count. The generator has to hold them itself. [round trip]

## 1. The grass `.xbg`, exactly

### 1.1 Container [decoded, docs xbm-xbg.md]

Version 0x0006002A, the ten mandatory chunks in the usual order (`LTMR EDON DIKS DNKS SDOL XOBB HPSB DOL\0 PMCP PMCU`), no `MB2O`/`ADKI`/`LTMD`. One node (the root, name `1_GrassSavannah_A`, identity transform, `extent` = sphere radius squared). Six parts `1_GRASSSAVANNAH_A_LOD0..5`, each one cluster, placement node 0xFFFF (root space). Same for a, a_short, b, c, f, g, sorghum; b, f and sorghum have two clusters in LOD0 and LOD1 (a short `SGRASS_ALPHATEST` cluster of tall seed-head cards, then the body).

### 1.2 Vertex format [decoded, round trip]

Every savannah grass buffer is flags `0x008A` = `0x0002` int16 position (8 bytes: x, y, z, w=1) + `0x0008` short2 UV0 (4 bytes) + `0x0080` colour BGRA (4 bytes): stride 16, one buffer per LOD, on all 18 savannah and sorghum packs checked (the groundcover and jungle b/c packs also carry a `0x0BCA` buffer with normals for their Generic-shader parts; not savannah).

- Position: `int16 * PosScale`, PosScale = `PMCP[1]`, translate `PMCP[0]` = 0. Savannah: 6.1037e-05 (= 2/32768), so +-2.0 m. Desert uses 3.05e-05 (+-1 m), groundcover 9.16e-05 (+-3 m): the scale is per file and free. [decoded]
- UV: `int16 * UvScale + UvTranslate`, `PMCU` = (0.5, 4.5778e-05) on a, a_short, c, g (range -1.0..2.0) and (0, 6.1037e-05) on b, f, sorghum (range -2..2). UV values are D3D (V=0 is the top row of the texture); the fc2model pack flips V (pack V = 1 - file V). Raw check: the vertex at pack (0.5363, 0.5108) is bytes u=0.5363, v=0.4892 in the file. [decoded]
- Colour: BGRA bytes. RGB = 128/255 = 0.502 on every vertex of every LOD of a, b, c (0.498 on g). Alpha is **constant over one card**, one of 16 values (26, 36, 62, 88, 109, 113, 118, 141, 156, 162, 169, 184, 209, 219, 231, 251 / 255 on a LOD0), 0.10 to 0.98: it is **not** root-low, tip-high as `fc2-grass.md` 1.2 says (a card's six vertices all carry the same byte; correlation with height -0.07). `grass.fx` uses it as `shown` in the brightening wave and blends it to 1 inside 25 m. [decoded, shader]
- windX/windY: not in the mesh. They are per tuft and constant over the tuft; how the engine picks them is the open item of `fc2-grass.md` 4.4. [decoded + shader; inferred that they are instance data: both are float4 inputs, and `0x2000` (TEXCOORD3) in the declaration builder is a short2, so a float4 TEXCOORD3 cannot come from the mesh stream]

### 1.3 Indices, LODs, bounds [decoded]

- u16 triangle lists, clockwise (D3D front face), one flat index block per LOD, offsets re-derived on write. No strips, no restart index.
- LOD storage: each LOD is its own part (`_LOD<n>`) and its own buffer in `SDOL`. The switch distance is stored **twice**: the part's LOD metric (`DNKS` meta +0x00) and the LOD record's distance (`SDOL`). They are equal in all 26 retail grass packs, 0 exceptions. a/a_short/b/c/f/sorghum: 18/36/60/96/144/240 m; g: 18/32/54/90/130/180; `_mp`: 15/25/50/55/60/100. Which of the two the engine reads, and the unit scaling (LodScale, KillLodScale), is [open] (the loader's consumer was not found; Ghidra at 0x10351480 is not a clean function).
- Bounds: per part, `DNKS` meta = sphere (centre xyz, radius) + AABB min + AABB max, in the part's own space (here the root's); model `XOBB` box and `HPSB` sphere = union of the parts, which holds in all 26 packs. Node `extent` (+0x40) = model sphere radius squared.
- savannah a: box x -1.734..1.467, y -1.281..1.198, z -0.388..1.096, sphere centre (-0.138, -0.013, 0.391) r 1.606.

| Mesh | File bytes | Verts LOD0..5 | Tris LOD0..5 | Clusters LOD0 | Materials (LOD0..5) |
|---|---|---|---|---|---|
| a | 30,358 | 861/310/160/64/23/8 | 588/160/80/32/9/3 | 1 | SGRASS, SGRASS, SGRASS, SGRASS_LOD2, SGRASS_LOD3, SGRASS_LOD3 |
| a_short | 30,486 | 863/312/160/64/24/8 | 588/160/80/32/9/3 | 1 | as a; z 0.80 |
| b | 33,894 | 966/378/160/64/23/8 | 665/217/80/32/9/3 | 1 (+ALPHATEST in the mesh) | SGRASS_ALPHATEST, then SGRASS |
| c | 30,230 | 861/304/160/64/24/8 | 588/160/80/32/9/3 | 1 | SGRASS_LOD2 x4 then LOD3 |
| f | 34,166 | 56+910/56+322/160/64/24/8 | 42+623/42+175/80/32/9/3 | 2 | ALPHATEST + SGRASS |
| g | 37,126 | 1086/416/160/64/18/8 | 770/256/80/32/9/3 | 1 | JGRASS (jgrass_d) |
| sorghum | 33,782 | 84+826/84+322/160/64/24/8 | 84+559/84+175/80/32/9/3 | 2 | ALPHATEST + SGRASS |

LOD2..5 are the same geometry on a, b, c, f, sorghum (160/64/23-24/8 verts). Each file has its own `header_word` (a 3490109608, a_short 93070366, b 1673146046, c 3417866214, f 645065636, g 2912931637, sorghum 702964819) and `material_word` 3 (a, a_short, a_mp), 2 (b, c, f, sorghum), 1 (g). [decoded]

### 1.4 Material (.xbm) [decoded]

`SGRASS` (`MADESLONGCHAMPS-M-2102200755785996`), `SGRASS_LOD2`, `SGRASS_LOD3` are the **same material under three names**: shader `Grass`, `DiffuseTexture1` = `graphics\vegetation\savannah\textures\sgrass_d.xbt`, `DiffuseTiling1` (1,1), `AlphaTestEnabled` 0, `AlphaTestValue` 128, `TwoSided` 0, `VertexColorEnabled` 1, `LogicalMaterialId` 19, `UVGroupMapChannel0` 0. `SGRASS_ALPHATEST` differs only in `AlphaTestEnabled` 1. The `Grass` descriptor (`descriptors.xml` line 243) declares only `DiffuseTexture1` and `DiffuseTiling1`; AlphaTest/AlphaBlend/BlendingType are engine-set (`ignore`). No normal, specular or tint slot. TwoSided 0: blades are one-sided, so winding matters. [decoded]

## 2. Round trip

All with `tools/JackAll/publish/cli/jackall-cli.exe` (built 2026-12-04).

1. `fc2model export 1_grasssavannah_a.xbg` then `fc2model extract --all`: the `.xbg` is **byte-identical** to the retail file (SHA-256 7152617708AECB94...). The three `.xbm` also byte-identical. [round trip]
2. Nothing in this mesh is dropped: positions, UVs (pack-flipped), colour RGBA, indices, per-LOD distances, per-part bounds, model box/sphere, node extent, both unexplained words and every chunk survive, because the pack carries them verbatim and `MeshDocument.ToXbg` re-derives only bookkeeping (`XbgFile.Derive`). windX/windY cannot be dropped: they are not in the file. [round trip, source]
3. The `.xbt` does **not** come back byte-identical under `--all` (350 KB + 1 MB re-encoded from the pack's PNG, lossy): an untouched texture is simply never written without `--all`. Re-encode of an unedited atlas is not needed. [round trip]
4. A readback of a built mesh re-extracts to the same bytes (decode, encode, compare: identical). [round trip]
5. Blender route not run (no Blender instance used). Source says: BlenderFC2 imports and exports **one LOD of a pack at a time** (`collection[PROP_LOD]`), keeps the other LODs untouched, cannot add a LOD tier, a node or remove a part (README "What it cannot do yet"; `export_xbg.py: build_mesh`), colour comes from `mesh.color_attributes[0]` and is written back through `_colours` (a FLOAT_COLOR "Colour" attribute, `import_xbg.py:195`). Its `refit_bounds` (`export_xbg.py:225`) rewrites every part's box and sphere to the box-centre sphere, and the model's, and every node's `extent`. None of that blocks authoring since we do not need Blender: a script writing the mesh JSON directly sidesteps all three limits (new LOD tiers need no scene). [source]

Where code would have to change for each loss: none needed for grass. For completeness: a per-vertex wind stream would need a new component in `XbgFile.Components/ExtraUvs` (vertex layout, `XbgFile.cs:229-266`), `MeshDocument.SupportedComponents`, `VertexEncoder.Encode` and `VertexStream`, and the engine's declaration builder (`0x1041D5E0`, flags table in docs) has no bit that makes a float4 stream element, so it would not reach the shader anyway.

## 3. Writing a new mesh: the proof

Script: `tmp/derived/fc2-grass-authoring/scripts/gen_patch.py` (generator), `verify_patch.py` (readback comparison). Steps:

```
python -I gen_patch.py out 480
jackall-cli fc2model extract out/patch.fc2model -o out/staging
jackall-cli fc2model export out/staging/mods/graphics/vegetation/savannah/1_grasssavannah_a.xbg -o out/readback.fc2model
python -I verify_patch.py out
```

The generator takes the retail pack as template (nodes, materials, both unexplained words, chunk list, part/cluster tables) and replaces `lods[*].geometry[0]` and each part's `bounds`, then the model `box`, `sphere` and node `extent`, using BlenderFC2's `_bounds` (box-centre sphere, encloses every vertex). It marks the mesh entry modified by adding `origin_sha256` to the manifest. Blades: 5 vertices, 3 triangles each (base pair, mid pair, tip), randomly leaned along their own azimuth, bent by up to 35 degrees, with an independent azimuth for the face so the blades are real 3D, rooted in a 2.9 x 2.2 m ellipse, 0.45 to 1.05 m long; per-blade data in the colour (R phase, G stiffness, B size class, A shown weight); the retail V bands. LODs keep every 1st, 2nd, 4th, 8th, 20th, 60th blade, wider as they thin.

Result [round trip]:

| LOD | Dist (m) | Verts | Tris |
|---|---|---|---|
| 0 | 18 | 2,400 | 1,440 |
| 1 | 36 | 1,200 | 720 |
| 2 | 60 | 600 | 360 |
| 3 | 96 | 300 | 180 |
| 4 | 144 | 120 | 72 |
| 5 | 240 | 40 | 24 |

`.xbg` size **93,636 bytes** (retail 30,358). Cost per LOD is 16 bytes a vertex and 6 a triangle plus about 2.3 KB of tables. The verifier: header word, material word, material list, PMCP/PMCU, chunk list, node fields, box, sphere, every part's bounds and LOD metric, six LOD distances, buffer flags `0x8A`, vertex counts and every index list are equal; worst error after the round trip is position 3.06e-05 (half a step 3.05e-05), UV 2.04e-05 (half step 2.29e-05), colour 1.96e-03 (half a step 1.96e-03). No extra stream appears. `ALL OK`. The layer (`out/staging`) is a valid one: `jackall-cli mod inspect` reports 1 file override, root at the top level. `mod build` and the engine were not run (no deploy). [round trip]

Also tested [round trip]: setting buffer and cluster flags to `0x088A` and supplying `uvs1` writes a 16-byte-plus-4 mesh (112,276 bytes) and JackAll reads UV set 1 back to 2.3e-05. Whether the engine's grass vertex shader receives the extra TEXCOORD1 element is [open] (the clean slot is TEXCOORD1; `0x1000` and `0x2000` would be TEXCOORD2 and 3, which the instance stream uses).

## 4. Limits

| Limit | Value | How known |
|---|---|---|
| Triangles in one cluster | 21,845: the cluster record's fourth word is `(ushort)(FaceCount * 3)` (`XbgFile.cs:996`). 22,200 builds without error and reads back right in JackAll, but the written word wrapped, and what the engine reads is not tested | [source, docs, round trip] |
| Vertices in one LOD buffer / cluster | 65,535 (u16 indices, u16 `vertex_count`). 100,000 builds without a word and comes back as 34,464 vertices | [source, round trip] |
| Clusters per LOD | 128 taken by the loader, clamped | [docs RE `CGeometryResource::Load`] |
| Position range | +-32767 * PosScale; PMCP scale is the file's own (retail 3.05e-05 to 9.16e-05, so +-1 to +-3 m); a vertex past it makes the writer **throw** ("past the 2 this model's PMCP scale can store"); a bigger footprint is a bigger scale and a coarser step | [round trip, source] |
| UV range | `UvTranslate +- 32767 * UvScale`; a UV past it **wraps silently** (2.6 read back as -0.40); `Steps()` casts unchecked | [round trip, source] |
| File size | no engine limit found; the biggest retail `.xbg` is 4.68 MB (`merc_kit`) and 7,280 blades built to 1.39 MB | [decoded, round trip]; engine side [open] |
| The writer checks none of the first two | only the Blender add-on's `rules.py` (`limits` from the pack) does; the generator must | [source] |

Bounding rules. The engine culls a part by its own sphere/box and the model's, so they have to enclose every vertex of every LOD (BlenderFC2's refit does; its own README warns that stale bounds make a part vanish). The cluster, as placed in the world, is another matter: each tuft counts as a sphere at the mesh box's centre with radius = the box's shortest side (`GetGeometryLocalBSphere`), the cluster sphere sits at the middle of those and its radius is the longest side of their bounds, so it is about twice what it needs [docs terrain-and-vegetation.md, One tuft]. That sphere is in the world's `boundingVolumeList`, baked at the retail mesh's box (radius 18-19 m on a 16 m cell), and the grass loader is the one that does read it (the RealTree note says its does not) [docs]. So: growing the footprint a little (the retail cluster sphere has several metres of slack) should be safe, a thinner z extent than retail changes the shortest side and so the tuft sphere (smaller, so no new clipping on that count), and a footprint grown by metres could clip at a cluster's edge. **Whether the mesh may grow beyond the retail footprint is [open], an in-game check**: keep to the retail box (x -1.73..1.47, y -1.28..1.20, z -0.39..1.10) until tested. The engine's own tuft placement and fire code are by position, never by mesh (`fc2-fire-contract.md`).

Cost reminder: `fc2-grass.md` 5 puts about 92 LOD0 tufts in a 90 degree view inside 18 m; each 1,000 triangles on LOD0 is therefore about 92k triangles in view on mean savannah, before LOD1..2 (the 18..60 m rings are 3,054 and 7,238 m2).

## 5. Texture

- `sgrass_d`: 1024 x 1024 DXT3 (explicit 4-bit alpha), 11 mips, stored as the split pair: `sgrass_d.xbt` (512 x 512, 10 mips, header names `..._mip0.xbt`, flags word 2, 349,764 bytes) and `sgrass_d_mip0.xbt` (1024 x 1024, one level, 1,048,736 bytes). [decoded]
- Layout, in file rows (V top-down) [decoded from the DDS, rows 0 to 1]: 0 to 0.12 two sorghum seed heads on transparent (left head U 0..0.5, right head 0.5..1); 0.125 to 0.50 an opaque grey-green horizontally streaked strip; 0.50 to 0.55 an opaque brown stalk strip; 0.55 to 0.74 a feathery grey spike on transparent; 0.74 to 1.0 two pink-brown feathery bundles on transparent. Alpha is 255 on the whole of rows 0.125 to 0.55.
- **Which part the savannah a/c/a_short blades read** [decoded, raw bytes]: file V 0.127 to 0.245 and 0.379 to 0.492, that is **the opaque streak strip**, U along the blade (one card runs U 0 to 1 base to tip, a V band of about 0.115, centre 0.186 or 0.436 of the file). The blade silhouette therefore comes from the card's pointed outline (root, two widest vertices, tip), not from the alpha. This corrects `fc2-grass.md` 1.2 ("v 0.51..0.87 of the atlas") which quotes the pack's flipped V, and any textured render that sampled it unflipped (the pink "seed strokes" in `png/*_textured_front.png`). [open: a game screenshot would settle it; the bytes are unambiguous]
- Write a new DXT texture at the same path: **yes** [round trip]. Painted a test atlas (tinted strip, an alpha ramp, a transparent block), set the pack's texture entry to role `owned` and ran `extract`: it wrote `sgrass_d.xbt` and `sgrass_d_mip0.xbt` with the same sizes and 512/1024 split, DXT3, 10 + 1 levels, and the decoded image matches to 48 dB (RGB) and 33 dB (alpha, 4-bit steps: 127 became 119). Needed because the manifest marks `sgrass_d` **shared** (the desert tuft `1_grassdesert_a`, savannah bold/aold use it too) and `Fc2ModelApplier` refuses to write an edited shared entry. Options: flip the role in the pack's manifest, run `jackall-cli xbt build <file.dds> <header.xml>` (docs xbt.md), or give our texture and material **new paths** (`Pack.add_texture`, `fc2model add-material`) and point the replaced meshes at them; the latter leaves desert, `_bold` and any other user of `sgrass_d` alone. [round trip, docs]
- Normal map: **not in data.** The `Grass` shader declares `DiffuseTexture1` and `DiffuseTiling1` only and the mesh has no normals or tangents (`0x8A`). A material cannot add a slot the descriptor does not list; the Generic shader does take one (the jungle groundcover materials) but then the draw leaves the `Grass` shader name that `RefreshHasGrass` keys on (fire and cover). A normal map therefore means our own pixel shader sampling a texture that the plugin binds, plus normals computed in the vertex shader from position or from the blade's data. [decoded, inferred]

## 6. Shipping it

The layer is a `mods/` tree; `jackall-cli fc2model extract` already writes it in that shape (`mods\graphics\vegetation\savannah\1_grasssavannah_a.xbg`, and `mods\graphics\_MATERIALS\*.xbm`, `mods\graphics\vegetation\savannah\textures\*.xbt` for what is edited). VSS Vintorez ships the same kind of file (`layer/mods/graphics/weapons/special/dart_rifle/dart_rifle.xbg` and `.xbt`/`.xbm`); build is `jackall-cli mod build --game "<install>" --layer <folder|zip>` (later layers win), and `mod inspect <layer> --game <install>` checks the shape. Same-path replacement is what the plan wants: the world's resource list refers to the mesh by path, so placement, fire and cover stay. Seven meshes (a, a_short, b, c, f, g, 2_sorghum) are the scattered savannah set; the unscattered `_aold`, `_bold` and the `_mp` twins need no change in single player. A mesh edit needs only the one file; a new texture or material needs its pair or its `.xbm`. `mod build` was not run here. [source, docs]

## 7. Open

1. Which LOD distance the engine reads (part metric or LOD record), and how the render config scales it. Set both, equal, as retail.
2. How the turn (yaw) reaches our shader: hash the clump position, or hook the instance-buffer fill. The retail stream has no yaw lane. [shader]
3. Whether a second UV set (`0x088A`) reaches the grass vertex shader as TEXCOORD1. JackAll writes and reads it.
4. Whether TwoSided 0 holds for a Grass material with no billboard (our blades are one-sided and their winding is clockwise front), and whether a patch can exceed the retail box without clipping at a cluster's edge (needs the game).
5. A Blender-side round trip of a grass pack (not run; unnecessary for a procedural generator).
6. In-game confirmation of the corrected UV reading in section 5.
