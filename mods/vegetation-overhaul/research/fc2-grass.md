# FC2 grass: what the game draws today

Marks: [data] read from a file under tmp/; [decoded] a decoded mesh, record or shader; [rendered] seen in a render; [docs] a docs page; [proto] the Sep 2008 prototype shader source in tmp/proto2008/shaders (retail names and registers match, so it is used as the source of the retail VS, but it is not retail); [Ghidra FarCry2_server 0x..] / [Ghidra Dunia.dll 0x..]; [inferred]; [open] not settled.
Made 2026-12-15. No game launch. Derived files: tmp/derived/fc2-grass/ (SOURCE.txt there lists commands; fc2model/ packs, png/, scripts/, density_summary.txt).

## 0. Bottom line

- Grass is **cards, not sheets of blades**: a tuft ("clump") is one `.xbg` of about 126 to 154 separate narrow cards (4 triangles each), about 3 m x 2.2 m on the ground and about 1 m tall, each card showing a painted bundle of blades from one shared 1024 atlas. A clump is placed at ground level with a random height scale around 0.64 and turned to face the camera heading. [decoded, rendered]
- Density is low: about 0.36 tufts per m2 on savannah ground (0.54 at the 90th percentile, 0.69 at most), so each point of savannah ground is under about 1.8 overlapping clumps. That is about 45 cards per m2, and a real grass field has thousands of blades per m2. [data, decoded]
- The per-tuft data is thin: position, a yaw the upright shader does not read, ground colour, a height scale, the ground normal, sky occlusion. Wind uses per-tuft weights on two global oscillator vectors already (no lockstep by construction); the retail vertex shader has no burn input, so burn must be applied on the CPU. [decoded, proto]
- The player has no displacement primitive; only the 22 vehicle archetypes do. [data]
- The lit vertex shader is already replaced by Sky Overhaul (`grass.fx`), so the vertex-shader route for a new look exists and its inputs are known (section 4).

## 1. Every grass mesh

Files: tmp/gamefiles/worlds/worlds/graphics/vegetation/{savannah,jungle,desert}/. Instance counts: tmp/derived/vegetation/resource_counts.tsv (every landmark file of w1 and w2) [data]. Meshes decoded with `jackall-cli fc2model export` into tmp/derived/fc2-grass/fc2model/*.fc2model [decoded]. All sizes are metres at scale 1; the shader then multiplies z by the tuft's height scale. Hull plan = convex hull of the vertices seen from above. A "card" is a connected component of triangles [decoded].

### 1.1 The scattered grasses (LOD0)

| Mesh | w1 instances (clusters) | w2 instances | Tris | Verts | Cards (tris each) | Card length x width | Box x, y, z | Hull plan | playerCoverage [docs] |
|---|---|---|---|---|---|---|---|---|---|
| savannah `1_grasssavannah_a` | 793,864 (19,372) | 682,036 | 588 | 861 | 126 (4, up to 8) | 0.93 x 0.14 | 2.91 x 2.22, z -0.25..1.02 | 5.0 m2 | 0 |
| savannah `_a_short` | 331,875 | 218,861 | 588 | 863 | 128 | as a, z to 0.80 | 2.8 x 2.2 | 4.8 m2 | 0 |
| savannah `_b` | 287,988 | 243,311 | 665 | 966 | 140 + 7 tall cards (6 tris, alpha-tested) | as a, z to 1.22 | 2.9 x 2.2 | 5.0 m2 | 1 |
| savannah `_c` | 395,207 | 286,621 | 588 | 861 | 126 | as a | 2.9 x 2.2 | 5.0 m2 | 0 |
| savannah `_f` | 167,047 | 117,426 | 665 | 966 | same body as b | as b | as b | 5.0 m2 | 1 |
| savannah `_g` | 109,711 | 120,713 | 770 | 1,086 | 154 (4, up to 12) | 1.06 x 0.11, JGRASS texture | 3.2 x 2.1, z -0.57..1.21 | 5.6 m2 | 1 |
| `2_sorghum` | 1,857 (w1 only) | 0 | 643 | 910 | 124 + 7 seed-head cards (12 tris) | as b | as b, z to 1.23 | 5.0 m2 | 1 |
| jungle `1_grassjungle_a` | 182,341 (7,016) | 199,608 | 1,148 | 1,484 | 168 (8) | 0.89 x 0.16 | 2.9 x 2.3, z -0.42..1.01 | 5.6 m2 | 0 |
| jungle `_b` | 33,322 | 35,791 | 680 | 824 | 36 blade cards + 37 broad-leaf cards (Generic, alpha-tested) | | 2.7 x 2.6, z to 0.83 | 5.8 m2 | 0 |
| jungle `_c` | 32,450 | 34,134 | 644 | 788 | 48 + 14 broad-leaf cards | | 2.6 x 2.5, z to 0.81 | 5.2 m2 | 0 |
| desert `1_grassdesert_a` | 2,509 (501) | 4,695 | 888 | 1,152 | 132 (7) | 0.63 x 0.08 | 1.4 x 1.2, z -0.27..0.67 | 1.2 m2 | 0 |
| `1_grassjungle_a_mp` | 3,680 | 13,839 | 1,148 | 1,484 | = jungle_a | | | | 0 |
| `1_grasssavannah_a_mp`, `_g_mp` | 0 / 31 | 1,062 / 0 | = a, = g | | | | | | 0 |
| `1_groundcover_a` | 41 | 250 | 180 | 153 | 9 large leaf cards (12 tris, one 36) | | 4.5 x 4.6, z -0.51..0.34 | 15.5 m2 | n/a |
| `1_groundcover_b` | 21 | 186 | 180 | 153 | 9 | | 3.9 x 3.8 | | n/a |

Not scattered in either world (zero instances): `_aold`, `_bold`, `_b_mp`, `_a_short_mp`, `1_grassjungle_b_static`, `_c_static`, `1_groundcover_c`, `_e`, `_f`, `1_jungle_clover01`. (`_bold` is listed with playerCoverage 1 in the managers [docs].) `_e` and `_f` carry the red error material. All `*_mp` meshes have the same geometry as the SP one with shorter LOD distances (15/25/50/55/60/100 m for the savannah and jungle a, against 18/36/60/96/144/240) [decoded].

Distribution [data resource_counts.tsv]: w1 grass is 2,340,025 of 2,472,226 placed instances; the four commonest are savannah a (34%), c (17%), a_short (14%), b (12%). Cluster sizes: savannah a has 793,864 tufts in 19,372 clusters = 41 per cluster (cap 255) [data, docs].

### 1.2 How the cards are arranged [decoded, rendered]

- Savannah a: 126 cards, each a strip 0.93 m long and 0.14 m wide (mean; a few reach 0.8 m wide), 4 triangles (two quads along the length), curved. The cards fan out from the centre, leaning outward, base at about -0.2 m (under the ground at the tuft's z), tips at up to 1.02 m. Mean top z of a card 0.68. Card normals lie horizontal (median 84 degrees from vertical) and their heading is concentrated: 5th to 95th percentile 46 to 107 degrees (median 87), so all cards face roughly the same way, which is the "within about 22 degrees" of the docs, and the billboard matrix then turns the whole clump to the camera [decoded; docs].
- Jungle a: the same, 168 cards 0.89 x 0.16, but normal headings spread wider (31 to 146 degrees): jungle cards are crossed. Desert: 132 cards 0.63 x 0.08, spread 20 to 160 degrees.
- From the side a clump looks like a flat fan of dense vertical lines; from above (top view) it is a round scatter of short strokes: the pictures are tmp/derived/fc2-grass/png/1_grasssavannah_a_lod0.png (flat, per card colours) and `1_grasssavannah_a_textured_front.png` / `_textured_top.png` [rendered]. A contact sheet of every mesh is `contact_sheet_front.png` and `contact_sheet_top.png`; each mesh has `<name>_lod0.png` (front, side, top) and the main ones `<name>_lods.png`.
- Surface: savannah a has 1.62 m2 of card per clump (one side), against a 5 m2 hull, so about 0.6 m2 of card per m2 of ground at the 0.36 density, before the texture's alpha (about 60% opaque on sgrass_d) takes about 40% away. [decoded, data]
- Vertex colour is 0.5 grey in RGB on all grass (the pixel path multiplies it by 4 with the ground colour); vertex alpha is constant over each card, one of 16 values from 0.1 to 0.98, a per-card "how far the wind shows" weight. [decoded; fc2-grass-authoring.md]
- UVs: savannah a uses u 0..1, v 0.51..0.87 with v flipped, which is file v 0.13 to 0.49: the opaque streak strip of the atlas, not the feathery spikes; jungle a v 0.76..1.0 flipped. The textured renders here flip v and show the wrong strip. [decoded; fc2-grass-authoring.md]

### 1.3 LODs [decoded]

Six LOD parts on the savannah, jungle and desert grasses (lod_metric = the switch distance the pack calls `distance`, metres: how the engine scales it is in section 3):

| LOD | 0 | 1 | 2 | 3 | 4 | 5 |
|---|---|---|---|---|---|---|
| distance savannah a (m) | 18 | 36 | 60 | 96 | 144 | 240 |
| triangles / cards, savannah a | 588 / 126 | 160 / 70 | 80 / 40 | 32 / 16 | 9 / 6 | 3 / 2 |
| triangles, savannah b | 665 | 217 | 80 | 32 | 9 | 3 |
| triangles, savannah g (dist 18/32/54/90/130/180) | 770 | 256 | 80 | 32 | 9 | 3 |
| triangles, jungle a (dist 16/32/54/90/130/180) | 1,148 | 490 | 126 | 28 | 9 | 3 |
| triangles, desert a (dist 18/36/60/96/144/240) | 888 | 204 | 60 | 16 | 8 | 3 |

Past LOD2 the cards are no longer 4-triangle strips but single quads, then the last two LODs are 6 and 2 cards. LOD3 is bigger per card: the LOD materials differ (`SGRASS` for LOD0..2, `SGRASS_LOD2`/`_LOD3` for 3..5 in savannah a, c); all use the same texture. Jungle b and c LOD0..2 mix a grass-shader and a Generic alpha-tested material; their LOD3 is Generic only.

### 1.4 Materials and textures [decoded]

| Material (xbm) | Name / shader | Texture | Used by |
|---|---|---|---|
| `MADESLONGCHAMPS-M-2102200755785996` | `SGRASS` / `Grass` | sgrass_d | savannah a, a_short, b, c, f, sorghum (LOD0..2), desert a |
| `SMAINGOT-M-2008050950620793`, `...625246` | `SGRASS_LOD3`, `SGRASS_LOD2` / `Grass` | sgrass_d | savannah a, a_short, c, LOD3..5 |
| `DMARCOUX-M-2007070351089142` | `SGRASS_ALPHATEST` / `Grass` | sgrass_d | savannah b, f, sorghum, bold: the tall seed-head cards |
| `DMARCOUX-M-2007062955548497` | `JGRASS` / `Grass` | jgrass_d | savannah g, jungle a, b, c |
| `SMAINGOT-M-2008020853630853` | `JGRASS_ALPHATESTGEN` / `Generic`, alpha test | jgrass_d + bananaleaves_s | jungle b, c broad leaves |
| `DMARCOUX-M-2007062858455467` (and 02, 04c, 05) | `JGROUNDCOVER01..` / `Generic`, alpha test + normal map | jgroundcover*_d, _n | groundcover |

All `Grass` materials: `AlphaTestEnabled` 0 (blended edges) except the `_ALPHATEST` one (test value 128), `TwoSided` 0, `VertexColorEnabled` 1, `DiffuseTiling1` 1, no normal map, no specular map, one diffuse texture only. The `Grass` shader name is what `RefreshHasGrass` keys on. [decoded; Ghidra FarCry2_server 0x096933A0 per fc2-fire-contract.md]

Textures (all DXT3, i.e. explicit 4-bit alpha, with mips):

| Texture | Size | Alpha | Contents |
|---|---|---|---|
| `savannah/textures/sgrass_d` | 1024 x 1024, 11 mips | mean 152/255, 60% above 127 | an atlas of strips: sorghum heads (top), an opaque stalk strip, then pale feathery grass spikes and pink-brown bundles in the lower half; the blade cards read the opaque streak strip (file v 0.13 to 0.49 for savannah a) |
| `jungle/textures/jgrass_d` | 512 x 512, 10 mips | mean 167, 65% | broad jungle blades and ferns |
| `jgroundcover01..04_d / _n` | 512 (04: 128), DXT3 and DXT5 normal | 43 to 66% | ground cover leaves |

Renders: png/tex_sgrass_d.png (colour on a checker, then the alpha) and the other tex_*.png [rendered]. The savannah texture is dry-coloured (pale straw to pink) and the in-game colour comes from the ground-colour word times the pixel path's gain (section 4); nothing in the data adds a green.

## 2. Density [data]

Source: a 1-in-6 sample of `landmarknear*.data.fcb`, 703 sectors with grass of w1 and w2 (711 decoded; the file list and commands are in tmp/derived/fc2-grass/SOURCE.txt; the instance totals of the sample match the full table within 2%). A sector is 64 x 64 m = 4,096 m2. Summary: tmp/derived/fc2-grass/density_summary.txt.

| Biome (dominant resource) | Sectors | Tufts per sector, mean / p90 / max | Per m2, whole sector | Per m2, non-empty 8 m cell | Densest sector |
|---|---|---|---|---|---|
| savannah | 479 | 1,257 / 2,215 / 2,820 | 0.31 | 0.36 (23.2 per 8 m cell, max 68) | 0.69 |
| jungle | 204 | 551 / 1,115 / 1,647 | 0.14 | 0.22 | 0.40 |
| desert | 20 | 33 / 62 / 91 | 0.008 | 0.04 | 0.02 |

(The docs' "about 96 per 16 m square" = 0.375 per m2 agrees.)

How it compares with the area one covers: a savannah clump's convex plan is 5.0 m2 (jungle 5.6, desert 1.2). At 0.36 per m2 the plan areas overlap 1.8 times on average (2.7 at the p90 sector, 3.5 at the densest); jungle 1.2; desert 0.05, so desert grass is isolated clumps. The mean spacing between clump centres is 1.7 m on savannah, against a clump 2.9 m across. The clumps overlap and mix three or four resources per sector (a, c, a_short, b ... [data]).

Other tuft data from the same sample [data]:
- Height scale (word 1 top byte, / 255): savannah median 0.64 (p5 0.50, p95 0.71; some 1.0 are the "0 read as FF" default), jungle 0.71, desert 0.94. So a savannah a clump of mesh height 1.02 m stands about 0.65 m tall, its root about 0.16 m below the ground.
- Yaw is uniform over 360 degrees, but the upright vertex shader does not read it (section 4).
- Ground colour bytes: savannah median about (45, 52, 66) of 255: dark, since the shader multiplies by 2.5 and 4 and a gain.
- Sky word RGB is about 255 in the open; its alpha median 176.

## 3. Draw distance and LOD

### 3.1 Config values [data: tmp/gamefiles/common/engine/settings/defaultrenderconfig.xml; patch/ copy is identical]

Presets: `ultrahigh`: GeometryQuality ultrahigh, VegetationQuality `veryhigh`. `veryhigh`: both veryhigh. Windows `high`: GeometryQuality **medium** and VegetationQuality `high`. `medium`: both medium; `low`/`legacy`: low and legacy.

| Key | ultrahigh | veryhigh | high (Geometry "high" block, used by the d3d10 high) | medium (Windows High) | low | legacy |
|---|---|---|---|---|---|---|
| ClustersLodScale | **0.8** | 1.0 | 1.1 | 1.25 | 1.25 | 1.5 |
| KillLodScale | 1.0 | 1.0 | 1.1 | 1.25 | 1.25 | 1.5 |
| LodScale | 1.0 | 1.0 | 1.1 | 1.2 | 1.2 | 1.5 |
| ClusterObjectMinSize | 0.02 | 0.02 | 0.02 | 0.04 | 0.04 | 0.05 |
| ClusterObjectMinSizeShadowScale | 1.25 | 1.25 | 1.50 | 3.0 | 2.0 | 3.0 |
| ClusterZoomFactorScale | 1.0 | 1.0 | 1.0 | 1.0 | 1.0 | 1.0 |
| MinZoomFactor | 0.10 | 0.225 | 0.35 | (unset) | | 0.70 |
| DensityLodScale (Logic.LightJungle / Savannah / Woodland) | 1 / 1 / 1 | 1 / 1 / 1 | 1 / 1 / 1 | 1 / 1 / 1 | 1 / 1 / 1 | 1.05 / 1.2 / 1.1 |

(Medium and low rows are read from the two blocks at lines 728 and 760; the table in the docs `vegetation-fire-weather.md` and fc2-fire-contract.md agree.)

The campaign multiplies the kill distance by a further 1.2 (`specialLodKillScale`, `gamemodesconfig.xml`, consumer not found) [docs, inferred].

Properties are registered at `CRenderGeometryConfig::RegisterProperties` (Dunia.dll 0x103F56E0): ClustersLodScale at +0x50, KillLodScale +0x58, ClusterZoomFactorScale +0x5C, ClusterObjectMinSize +0x84, "Change the clusters LOD scale." / "Change the Kill LOD scale." [Ghidra Dunia.dll]. `gfx_DensityLodScale name scale` changes a zone's density scale live; `DensityLodScales` keys are zone logic ids (`Logic.Savannah` ...) [Ghidra Dunia.dll string 0x10E51D94, docs].

### 3.2 What they do [open, partly inferred]

The consumers of these fields in the renderer were not found: the server has no renderer, and in Dunia.dll the registration and the console command sit in code Ghidra has not analysed (0x10405223 has no function). So the exact formulas are **open**. What is known or reasoned:
- Community-reported: lower values give a farther distance (KillLodScale "can be 0.7 with a minimal performance hit", below that trees and bushes flicker) [docs modding/guide/graphics.md]. So a scale divides or inversely scales a distance; ClustersLodScale 0.8 at ultrahigh against 1.0 at veryhigh would push cluster LOD changes 25% further out. [community-reported]
- The mesh's own LOD distances (section 1.3) are the thresholds: 18/36/60/96/144/240 m for the savannah grass; the last is the farthest a clump is drawn unless a kill distance is separate [inferred]. The `_mp` versions ending at 100 m support that the last LOD distance ends the draw. [inferred]
- ClusterObjectMinSize is a minimum projected size: a 16 m cluster's bounding sphere has a radius of about 18 to 19 m [data: `boundingVolumeList` of landmarknear5161], so a size test at 0.02 would only drop a cluster around 900 m: it does not bind before the 240 m LOD end. At 0.04 (Windows High) it would not either (about 470 m). [inferred]
- So at ultrahigh grass is drawn out to about 240 m (about 200 m at the campaign's 1.2 kill scale, if that works as read), thinning only by LOD (a clump becomes 2 cards at 144 to 240 m). There is no density thinning by distance in the data: `DensityLodScale` is 1.0 at every preset except `legacy`, whose 1.2 on savannah is the only per-zone thinning [docs]. At Windows High: the same distances times 1.25 and 1.2 (shorter: about 192 m LOD end), the lighter grass shader (below), and `Mesh_Grass` GRASSQUALITYCONSOLE.
- How it fades or pops: no dither or alpha fade in the lit pixel path (it draws `texture x light`, fogged); the vertex shader's `far` term (distance 25 to 455 m) only raises the wave contrast and wind amplitude, not opacity. So LOD changes and the end of the range pop. [decoded, inferred]

### 3.3 What GRASSQUALITY* does to the shader [proto mesh_grass.fx lines 40-67; the retail option names and the `add` rows are in defaultrenderconfig.xml `Vegetation`]

`Vegetation` quality: `low` adds GRASSQUALITYLOW, `medium` MEDIUM, `high` CONSOLE, `veryhigh` HIGH (the ultrahigh, veryhigh presets); the options are set nowhere else (`shader-objects.md`).

| Option | Defines | What it changes |
|---|---|---|
| HIGH | SPECULAR, RENORMALIZE, USEDIFFUSEWAVE, USEFAKESPECULAR, MOTION | wind with the length-preserving sway, diffuse wave brightening, fake specular |
| CONSOLE (Windows High) | the same plus CHEAPSIM | sway added at x1.5 with no renormalise |
| MEDIUM | USEDIFFUSEWAVE, CHEAPSIM, RENORMALIZE, MOTION | no specular |
| LOW | CHEAPSIM, MOTION | no wave, no specular |

Sky Overhaul's `grass.fx` computes `swayed * sqrt(dot(turned,turned)/dot(swayed,swayed)) + offset`: that is the non-CHEAPSIM branch, so the replaced shader `736F4429` is the GRASSQUALITYHIGH variant [decoded]. A modded replacement on a High preset would be the CONSOLE variants, which Sky Overhaul does not cover [inferred].

## 4. The vertex shader today

### 4.1 Source of the math

Retail lit VS: `736F4429` and kin (sun with one shadow slice, shadow cascades `50B69F13`, bent `0701D375`, unshadowed `A08FE8BF`, omni, spot ...) [docs shader-objects.md]. Sky Overhaul's replacement is mods/sky-overhaul/src/shaders/grass.fx (`MainVS`, `CascadedVS`, vs_3_0, built into `grass_vs.h` and `grass_cascaded_vs.h` by CMake and installed by src/foliage.cpp over the engine's shader of that kind), which "places, sways, fogs and shadows operation for operation as the engine's" [docs, source]. The prototype `mesh_grass.fx` (proto) shows the original intent including BENT. Both agree.

### 4.2 Inputs per vertex and per tuft [decoded from grass.fx's `Vertex` struct]

Per mesh vertex: `position` (int16 decompressed by `MeshDecompression` c74: `pos * y + x`), `uv` (`* w + z`, times `DiffuseTiling1` c81), COLOR0 (rgb 0.5 grey, a = wind weight).
Per tuft (the instance stream, one 32-byte-record's worth):
- TEXCOORD2: `clump` xyz = the tuft's position as a fraction of a **5120 x 5120 x 256 m box**, stored `*2-1`, w = ground normal x;
- COLOR1 `clumpColour`: rgb = ground colour, w = the height scale;
- FOG-semantic `ground`: w = ground normal y; TEXCOORD5 `sky`: sky occlusion rgb;
- TEXCOORD3 `windX` (4 values) and TEXCOORD6 `windY` (2 used): **per-tuft wind weights**, each `*2-1`.
The yaw (sin, cos) of the record is not an input of the upright VS. The bent shader `0701D375` takes a rotation from instance data (the `CClusterBendData` the vehicle displacement writes) [docs, proto]. [decoded]

### 4.3 The math [grass.fx; proto mesh_grass.fx lines 355-520 for the same steps]

1. `model = pos * y + x`; `turned = model * GrassCylindricalBillboardMatrix` (c32..c34, xyz only): the same camera heading for every clump, so each faces the eye; `turned.z *= height scale`. [decoded, proto]
2. Wind weight `w = saturate(turned.z * 0.5 - 0.1)` (the proto's `(z-0.2)/2`): zero below 0.2 m of scaled height, full at 2.2 m, linear between: at a 0.65 m clump the tips reach only 0.22 of the wind. [decoded]
3. Wind offset: `wind = (dot(2*windX-1, WindSimParamsX), dot((2*windY.xy-1, windX.zw*2-1), WindSimParamsY))`, times `w`, times `1 + 3.5 * far` where `far = saturate((distance - 25) * 0.002325)` (the "distant specular" boost: wave amplitude 4.5x from 480 m). The vertex alpha is not in the offset; it feeds the wave brightening. [decoded, proto]
4. Placement: `swayed = turned + offset`; `moved = swayed * sqrt(|turned|^2 / |swayed|^2) + offset` (the HIGH, non-CHEAPSIM branch keeps the vertex's length so blades swing rather than stretch); `world = clump * 5120/5120/256 box + moved`. [decoded]
5. Lighting is entirely in the VS (grass.fx's own light replaces the engine's). The engine's: ambient `(instance colour * 2.5 + sky) * SkyColor * 0.5`; sun `saturate(ground normal . sun) * LightColor` plus a `pow(.,7)` glint on a pattern from wind; all times instance colour times vertex colour times 4, times `1 + wave`, where `wave = saturate(offset.y*5 - offset.x + 0.25) * min(w, 0.25)` and a shown-alpha blend that goes to 1 near the camera (`lerp(vertex alpha, 1, near^2)`, `near` over 25 m). The pixel shader: `texture * (TEXCOORD1.rgb + TEXCOORD2.rgb * shadow)`, fogged by the two `.w`. [docs, decoded]
6. BENT (vehicle displacement) [proto, docs]: `coefBent = saturate(K.z)`; wind offset `*= coefBent^2`; position bent by the rotation matrix from the instance (axis perpendicular to the push, angle up to 0.6 x 90 = 54 degrees) lerped in by `weight.y = saturate((z-0.2)/2*6)`, so the bend acts on a card's upper part; `z -= 0.5 * saturate(-K.z)` for grass pressed to the ground; colour dims `*(coefBent*0.25+0.75)`.

### 4.4 Wind: what holds what, and who writes it

- `WindSimParamsX`, `WindSimParamsY` (c65, c66): two global float4. Their constants are registered at Dunia.dll 0x10379A90 (`FUN_10379a90`, the string at 0x10E4748C) [Ghidra Dunia.dll]. **Who writes the values each frame was not found**: no named writer in either binary. What feeds the wind: the environment's `WindForce` and `WindDir` (`CDynamicEnvironmentManager::ApplyWindToEnvironment`, FarCry2_server 0x09158660: the RealTree manager takes force and direction, `C3DEngine::SetWindAverageVelocity` takes `floor(force * 0.0917) * (cos, sin, 0)`, so about force/10.9 m/s) and the render config keys `GrassWindFactor` 0.1714 (lerped over 1 s), `GrassWindMin` 0.4, `GrassWindMax` 2, `GrassMotionFrenquency` 7 and `...2` 3, `GrassMotionOnSlope` 1.5, `GrassMotionPerturbationSin1/2` 0.1/0.3, `...Radius1/2` 0.1 [data, Ghidra]. The shape (two vectors dotted with per-tuft weights) is [decoded]; reading the four values as "a few shared oscillators with the frequency, perturbation and wind-factor keys" is [inferred]. [open]
- **Per-tuft phase**: yes by structure. Each tuft has its own windX and windY weights (6 numbers `*2-1`), so tufts with different weights move differently on the same oscillators; not lockstep. But how the weights are chosen is [open]: they are not in the 32-byte tuft record (position, turn, three colour words). The record's `+0x14` is its own running index (AddInstance: `puVar6+0x14 = count + 1`, FarCry2_server 0x098139F0), the likely seed [inferred].
- Height weighting: step 2 above. Only the first 2.2 m matter; no lean at rest unless `WindSimParams` has a mean; no height-bend power law.
- The effect seen: a travelling brightness wave (fake specular) with small sway; the sway is the dot product of the weights with the sim vectors times the height weight, and the sim vectors' magnitude is not known [open].

### 4.5 Burn factor

Not in the VS or PS. `grass.fx` (the engine's operation for operation) has no burn input in the stream (it lists position, colours, wind weights, sky, ground only) and the PS is `texture x light`, so the factor `CClusterBurnData` (one float per tuft, 1 = intact) is **consumed on the CPU**, when the instance data is built, most likely as a scale or colour change or by dropping the tuft; which one is [open]. The prototype VS also has no burn term [proto, fc2-fire-contract.md]. The ground's scorching is drawn by the terrain (`BurnNodes`, `BurnTerrain`) [proto, docs].

### 4.6 What FC3 does differently [tmp/derived/fc3-shaders; mods/vegetation-overhaul/research/fc3-vegetation-tech.md]

- Same global pair `WindSimParamsX/Y`, same per-instance weights (v7, v8) but **height weighting linear and sized**: `bend = saturate((1.4 h - 0.2) / size)` with `h = pos.z * vertex bend mask`, then `xy += bend * (wx, wy) * 1.5` (FC2 does `w = saturate(z*0.5 - 0.1)` and CHEAPSIM/HIGH). FC3 divides by the object's size so tall plants bend by the same fraction; FC2's weight saturates at 2.2 m absolute.
- FC3 has an explicit **per-instance rotation** (sin/cos stream `InstanceSinCosScaleTint`) applied after the wind: grass is not forced to face the camera in the shown disassembly [fc3-vegetation-tech.md: the cylindrical billboard matrix is in every global block, used for far billboards]; FC2 always turns clumps to the camera heading.
- Per-instance **burn input** in the vertex stream (`InstanceGrassBurnInfo`, `v10.x`): burnt instances move by `BurnParams2.x`, wind is damped, three burn terms reach the pixel stage; FC2 has none.
- Dithered LOD fade (`DitheringNoiseSampler`, 90 VS), curved-horizon drop, deferred G-buffer pixel output; FC2 draws forward-lit, with no fade.

## 5. Cost

- **Submission** [inferred]: grass is drawn as clusters through `ClusterInstancing="2"` (config; the value's meaning not decoded) with the instance streams of section 4.2 (Dunia strings `InstanceGrassWindParamsX/Y`, the VS's instance-fed attributes), so one clump mesh is drawn for a cluster's tufts in one instanced draw per LOD and material (a cluster holds at most 255, about 41 on average for savannah a, up to 96 across resources per 16 m). Passes: the depth pass, the sun/ambient lit pass (with or without shadow), and an additive pass per light that touches grass; the doc measured 374,226 instances through the shadowed pass in long grass in one turn [docs]. Exact draw counts are [open].
- **One tuft**: savannah a LOD0 = 861 vertices / 588 triangles, 1.4 vertices per triangle; the VS runs the whole light per vertex (section 4.3), so vertex count rather than fill is the first cost [inferred]. Not measured.
- **Triangle budget** [inferred from data and an assumption that the mesh LOD distances are metres and that the LOD ends the draw]: savannah density 0.36 per m2 (non-empty cell), a mean-mesh LOD table of 588 / 160 / 80 / 32 / 9 / 3 triangles:

| Ring | Area (full circle, m2) | Tufts | Tris |
|---|---|---|---|
| 0..18 m (LOD0) | 1,018 | 366 | 215k |
| 18..36 | 3,054 | 1,100 | 176k |
| 36..60 | 7,238 | 2,606 | 208k |
| 60..96 | 17,200 | 6,200 | 198k |
| 96..144 | 35,600 | 12,800 | 115k |
| 144..240 | 115,500 | 41,600 | 125k |
| Total | 180,000 | 64,700 | about 1.04M |

  A camera of 90 degrees takes a quarter: **about 16,000 tufts and 260k triangles in view** at ultrahigh on mean savannah, 1.5x that on a p90 field (0.54 per m2), 0.5x on jungle (0.22 per m2). So the whole of savannah grass is about 260k triangles and 360k vertices per pass: a richer tuft costs in proportion to the tufts: replacing each LOD0 clump with 1,000 triangles would add 150k in the first 36 m only if LOD1 stayed as it is. The far rings (96 to 240 m: 53k tufts in the circle, 13k in view) cost almost nothing as 3 to 9 triangle tufts and can take richer geometry for the same budget as the near ring. [inferred]

## 6. Player interaction and burning as seen

### 6.1 Displacement [data; Ghidra FarCry2_server 0x094D5930]

- Only `vehicle.Land.*` and `vehicle.Sea.*` archetypes carry `CGrassDisplacementComponent` (22 of them in the world 1 entity library, tmp/derived/world1-entitylibrary/entitylibrary.xml; the same in world 2 [docs]): primitive slot 0 is a **Quad** (`selPrimitiveType` 3) with `vPosition` (0, -0.5, 0), `fWidth` 2.5, `fLength` 9, and slot 1 is None (0). `bBreaksGrass` is True on every car and boat except `vehicle.Land.BigTruck` and its Scripted one (False). No character, animal or player archetype has the component. [data]
- The schema of a primitive (JackAll `binary_classes.xml`): `bBreaksGrass`, `fLength`, `fWidth`, `selPrimitiveType` (None, Sphere, Segment, Quad), `vPosition`, `vStartPoint`, `vEndPoint`. A sphere uses `vPosition`; its radius is a field at `+0x14` of the primitive object, which maps to an attribute that is not visible in the instance data (`fWidth` is the likely source for a sphere) [decoded; the radius source open]. A segment uses `vStartPoint`, `vEndPoint` and a width.
- What `CDisplacementSphere::DisplaceGrass` does: it finds the grass clusters intersecting the sphere, creates a `CClusterBendData` for each (8 bytes per tuft) and, per tuft within the radius R in XY (and in the z span), computes `t = (R - d) / min(R, 0.25)` clamped to 0..1 (so the push ramps over the outer 0.25 m of the sphere), the bend angle `t * 90 degrees * 0.6` (up to 54 degrees), around the axis perpendicular to the direction from the centre, writes the rotation (6 bytes of matrix as `*0.5+0.5` per byte) and `~t` in the alpha. If `bBreaksGrass` and t above 0.75, bit 24 of the second word is set and the tuft is skipped from then on (stays flat). Which tufts the bend applies to is by position, not mesh. [Ghidra]
- So a sphere on the player is a **data edit** (a Primitive in `CGrassDisplacementComponent` on the player archetype) with the one unknown that the sphere's radius field must be tied to its attribute and that the component re-runs each tick for a moving entity (not read) [open]. The bent VS variant of the grass already exists, so the look of a parted clump is the shader's (a rotation of the card and a 54-degree lean at most).

### 6.2 Burning [Ghidra FarCry2_server; docs; fc2-fire-contract.md]

- A burn stim in an `IgnitorZone` makes a `CFireRegionComponent` whose grid of fire nodes (`GridResolution` 3 m on `Region.Savannah`) finds the tufts by position and writes **one float per tuft** into the cluster's `CClusterBurnData`, created on first fire, initial 1.0 (`CSceneClusterData::CreateBurnData` 0x09747880: fills with 0x3F800000). `UpdateBurningGrass` (0x08B3F960) lowers it to `1 - (1 - 0.5k)(1 - f)` per tuft with k the distance weight; `SetBurningGrassState` (0x08B40370) writes the node's factor, ramping 1 to 0. No mesh filter: any tuft of any cluster in the zone gets a float. [Ghidra, docs]
- How it is shown: **the retail VS and PS have no burn input** (section 4.5), so the renderer applies it before the draw; the look (tuft shrunk, darkened, dropped) is [open]; the stealth code treats a burnt tuft as no cover. The terrain draws the scorch. Do not assume a texture swap: the grass materials have one texture and no burnt-texture slot (unlike RealtreeTrunk's `BurntDiffuseTexture`).
- A new grass mesh burns as long as it is a graphic cluster in the world's `managers.fcb` `ResourcesList` (flags: `Grass` material name sets bit 0x80) and in an ignitor zone; tufts are found by position, never by mesh [fc2-fire-contract.md]. If the overhaul draws grass its own way, it must read the same per-tuft float (or the same CPU path must still run on the tufts it keeps).
- Respawn: `CFireRegionNode::RespawnGrass` (0x08B41FD0) sets the factor back to 1.0 at once, resets fuel and health 40 and clears the burning state; it runs only after `ResetAfterBurnDelay`, which is **0 on `Region.Savannah`, `.Jungle`, `.SmallPatch`, `.Tirepile` and `.MP`** (15 only on gas and oil puddles) in the managers data, so burnt grass stays burnt until its cluster streams out or `CFireManager::Reset` runs. The delay is a `managers.fcb` value. [docs]
- Stealth: `CStealthComponent::InHighGrass` ignores burnt tufts; an unburnt tuft within 1.5 m of a mesh with `playerCoverage` 1 hides a crouched player (b, f, g, bold, sorghum only) [docs ai.md].

## 7. Open

1. The renderer's use of `ClustersLodScale`, `KillLodScale`, `ClusterObjectMinSize` and `DensityLodScale` (consumers in unanalysed Dunia.dll code), so the real kill distance and the real direction of the scales are unconfirmed; the 240 m end is read from the mesh's last LOD only.
2. The writer of `WindSimParamsX/Y` and how the six per-tuft wind weights are chosen (the record's +0x14 index is the likely seed).
3. The consumer of `CClusterBurnData` (scale, colour or drop).
4. The sphere radius field of a displacement primitive and whether the component runs each frame for a walking player.
5. How many draw calls a savannah view issues (instanced draws per cluster, per pass) and the real GPU cost of grass: not measured; a `/perftest` run would settle it.
6. Whether the CONSOLE/MEDIUM/LOW vertex shaders (the Windows High, Medium and Low presets) differ from the HIGH one in the lit objects beyond the `CHEAPSIM` branch; only the HIGH one was compared against Sky Overhaul's source.
