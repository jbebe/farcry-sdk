# FC3 vegetation asset census (2026-12-15)

Evidence tags: [listing] file listing, [decoded] read from bytes, [converted] jackall-cli result, [rendered], [inferred].
Everything is in `c:\Projects\FarCry2\tmp\derived\fc3-vegetation\` (SOURCE.txt has the commands). Note
`tmp\derived\fc3-vegetation-config` already holds FC3's realtree/wind/fire config (defaultrealtreeconfig.xml,
realtreetrunk.xml descriptor, firerealtree*), not re-read here.

## Headline
- FC3 uses RealTree too (72 `.rtx`), so all tall trees, palms, large bushes, bamboo, banana/cibotium/monstera
  plants are `.rtx`, not meshes [listing]. But it is a NEWER revision: version word 0x118 (FC2 is 0x88), a short
  name at +0x20 instead of a 256-char path, and no readable material paths [decoded]. FC2's LoadSkeletal would reject
  it. No decoder exists; every tree geometry is therefore not usable without new RE.
- Everything that is an ordinary `.xbg` (grass tufts, low plants, ferns, vines, stumps, billboards) converts with
  `xbg from-fc3`: 202 of 227 [converted].
- No SpeedTree (.srt/.stf) anywhere [listing]. No fern filter hit by name (ferns are cibotium / amau / phoenix).
- Biome: Hawaiian-style tropical island. Little fits African savannah or desert, except grasses, bamboo, banana,
  coconut/phoenix palms, dead trees, and a few jungle plants.

## Q1 Inventory (fc3_main.fat only; common/patch have none by these filters) [listing]
Filter yields: vegetation 534 files (72 rtx, 210 xbg, 236 xbt, 16 hkx); grass 823 (670 are _materials bins); tree 280 (mostly
behaviortrees/dialog, unrelated); bush 50; palm 17; foliage 17; burnt 6; fern 0; speedtree 0; plant 202; nature 711 (caverns, rocks).
Textures: 142 distinct (many have `_mip0` siblings) .

Folders under `graphics\__fc3_graphics\_common\vegetation\`:
| Folder | Files | Kind |
|---|---|---|
| realtree\trees | 72 rtx incl. | tall trees, palms, shrubs, dead trees, bamboo, mangrove, seaweed, cannabis, sugarcane (60 rtx) |
| realtree\plants | 11 rtx (hy_*) | banana a/b, cibotium a/c/d, monstera a/c, phoenix a/b, taro, ladder |
| realtree\trees .xbg | 10 | mangrove root meshes, occluder boxes (occ_*, om_*: 1.3 KB) |
| low_grass | 73 xbg | the "LOW_" scatter set: grass, meshgrass, bush, banana, cannabis, jungle combos, water/underwater grass, rice, bamboo, dead grass/foliage |
| groundvegetation | 100 files | 52 impostor billboards (`billboard_<species>_vistabill`), shadow blobs, hemp, pipili, pohuehue, hanging vines (vines_*), mangrove roots, water plants |
| brokentree | 10 | broken coconut, broken trees, stumps with cover |
| wallclimbing | 12 | cliff vegetation (hanging foliage walls) |
| _textures | ~230 | barks, leaves_plants, leaves_trees, groundvegetation |
Others: `singleplayer\nature\trees` (citrabase 8101 tris, citratree, deadtree, treebark), `nature\grass_and_plants` (mushrooms, oldtree, vinewall), `temple_citra_vegetation_01` (6.4k tris), sidequest cliff vegetation.

Rtx species (name -> real plant) [inferred from names]:
coconut a-e (Cocos nucifera), hala a/b (Pandanus tectorius), hibiscus a-c + bush (Hibiscus tiliaceus), ironwood (Casuarina equisetifolia),
kawau (Ilex anomala), koa a-c + bush (Acacia koa), mamane a-e + bush (Sophora chrysophylla), mangrove a/b + coastal (Rhizophora), naupaka a-e (Scaevola),
bamboo a/b, cannabis, sugarcane, ti (Cordyline), seaweed a-c, dead_a-d + dead_bush_a, hero a/b (hero tree), vinehang_c;
plants: banana, cibotium (Hawaiian tree fern), monster (Monstera), phoenix (Phoenix palm/fern-like), taro, ladder.
No burnt-variant mesh/rtx exists. "burnt" filter yields only burntwood_01 generic wood textures.
Impostors: 52 `billboard_*_vistabill*.xbg`, 3-12 triangle fan cards, 1 LOD at 500 m [converted/rendered], plus shadow blob quads (shadow_vistabill_5/10/20m) [listing]. Their textures are the `billboards_*` atlases (trees drawn as 2D images) [rendered].

## Q2 Numbers [converted, from fc2model census; census.txt has all 200]
| Mesh | LOD0 verts/tris | LODs (tris) | Extent |
|---|---|---|---|
| low_grass_a (grass tuft) | 402 / 224 | 3: 224,106,38 | 3.8x3.2x0.6 m |
| low_meshgrass_a (grass) | 100 / 60 | 4: 60,45,15,2 | 2.7x2.3x0.8 |
| low_meshgrass_junglea | 242 / 124 | 3 | 3.5x3.8x0.6 |
| low_bush_a | 81 / 80 | 3: 80,51,25 | 2.4x2.2x1.3 |
| low_banana_mesh_a | 183 / 260 | 3: 260,114,48 | 1.8x1.9x0.8 |
| low_phoenixb_mesh_a (fern-like) | 111 / 144 | 2 | 2x2x0.95 |
| low_cannabis_a | 134 / 114 | 3 | 0.8x0.8x1.9 |
| low_rice_a | 850 / 750 | 3: 750,340,2 | |
| low_junglecombo_a | 768 / 616 | 2 | |
| coconut_a_broken01 (felled palm) | 834 / 841 | 3: 841,366,250 | 8.8x12x8.8 |
| mangrove_roots_a | 1595 / 773 | 3 | 8x7x2.8 |
| tree_broken_01 / treestumps_cover_01 | 625 / 1054 | 5 / 4 | |
| vines_roots_a | 3121 / 4824 | 4 | 8.9 m tall |
| citrabase_01 (big tree base prop) | 7884 / 8101 | 4 | 20 m |
| billboard_* | 5-12 verts | 1 | 5-26 m |
Meshes have 1-6 LODs (grass 2-4). The rtx tall trees are 70-295 KB each (sum 8.4 MB), triangle counts unknown (no decoder).

## Q3 Materials [decoded strings of fc3-materials .material.bin; 159 reference vegetation textures]
Material "shader/type" names found: `Grass` (52 mats; used for grass tufts, bushes, billboards, cannabis), `Leaf` (28), `BigLeaf` (9; banana/monstera/coconut leaf),
`RealtreeTrunk` (29; every rtx trunk), `Simple` (13; vines, water plants, banana mesh, bark), `Generic_FC3` (14), `Generic_FC3_LQ` (12; dead foliage), `Vines`, `Ground_Vegetation`, `VistaTreeBB_*` (impostor), `Cap_trunk`/`HY_Cap`.
Texture sets (suffixes): Grass: diffuse(alpha in DXT) + `_s`/`_spec`. Leaf: diffuse + `_n`/`_norm`/`_normxx` (+ spec). BigLeaf: diffuse + `_mask` + `_n` + `_s`. RealtreeTrunk: diffuse + `_n` + `_s` (+ `burn_bark_d`). Simple: diffuse + `_n` (+ `_s`).
Burn: YES a charred bark diffuse `burn_bark_d.xbt` is referenced by 22 trunk materials (realtree trunks blend toward it) [decoded]; `burntwood_01_d/_n` generic. No burn mask map found. Fire logic data is in fc3-vegetation-config.
Resolutions (142 textures) [decoded]: 2048:19, 1024:51, 512:40, 256:22, 128:9, 32:1. Formats DXT1 50, DXT3 56, DXT5 36. Leaf/billboard atlases are 1024-2048.
Materials cannot be used by FC2 (FC3 shader names, .material.bin); each needs a new FC2 .xbm and diffuse/normal re-encoding (build_fc3.py baked_texture/encode path as for animals).

## Q4 Vertex format [decoded via fc2model buffer_flags]
Only two formats: 0x0CA (pos int16, uv short2, normal, colour; 20 B) and 0x0BCA (adds second UV, tangent, binormal; 32 B). 427 buffers total (0xca 260, 0xbca 167). No skinning, no bone weights anywhere.
So there is no packed wind data other than vertex colour: colour RGB is a grey ramp that rises with height (r=0.98 vs z on grass tufts, 0.74-0.79 on banana/phoenix), alpha varies per vertex (bush a=0.10-0.24, broken coconut a=0.5-1) - bend weight and AO/tint. Vines have constant colour. [decoded]
One vegetation mesh (low_meshgrass_static_b) carries flag 0x1000 (third UV) = unknown to FC2's decoder, failed to convert.

## Q5 Biome fit [inferred]
Could pass in Africa/FC2: grasses (low_grass_*, meshgrass_*, dead grass, rice/reed-ish), banana (banana_a/b, low_banana), coconut + phoenix palms (coastal/Congo-ish; phoenix = date-palm relative), bamboo, Cannabis (jungle weed), sugarcane, taro, dead trees (dead_a-d, dead bush), felled trees/stumps, cliff and hanging vines (jungle), mangrove (coast), monstera/cibotium-like jungle plants (tropical but not typical Africa), ironwood/Casuarina (Africa coast exotic).
Clearly not: koa, mamane, naupaka, kawau, hala (pandan sort of fine on coasts), cibotium tree fern, ti, kanawao; and nothing resembles acacia umbrella, baobab, aloes/succulents, saguaro or desert scrub. The savannah and desert character FC2 needs (acacia, baobab, tamarisk, aloe, thorn scrub, dry grass) is not in FC3. Reading billboards_gen/jungle atlases: broadleaf round-crown trees and palms in a tropical style.

## Q6 Conversion test [converted]
`xbg from-fc3` on all 227 vegetation .xbg: 202 ok (201 exported to fc2model; 1 converts with a warning for the 0x1000 third-UV buffer).
Failures: 25, all "Trailing bytes" (e.g. consumed 14828 of 16100): occludingvegetation_a, vines_hang_a, vines_wall_a/b, low_foliage_dead_a, low_plantmesh_c, 9 occluder boxes (occ_*, om_*), treestumps_cover_04/05, cliff_vegetation_b/c/coastal_c, oldtree_01, citratree_01, deadtree_01, treebark. Trailing bytes are an unknown chunk after the end - likely extra data in the larger meshes (all failing files are not unusual in size); unexamined.
Representative: grass low_grass_a ok; bush low_bush_a ok; banana/phoenix fern low_banana_mesh_a, low_phoenixb_mesh_a ok; palm: coconut_a_broken01 ok (the live palms are rtx = no conversion); tree: tree_broken_01, treestumps ok; vines, billboards ok.
Lost/unsupported: materials (names are FC3 material.bin ids, need new .xbm via --material), every material setting (shader, alpha test, wind), all FC3 textures need re-encoding for FC2 (DXT already; probably copy+xbm), third UV streams, .hkx collision (stays FC3). Vertex colour, UV0/1, tangents and LODs all carry over [fc2model]. FC2 engine must accept 0x0CA (20 B): FC2 retail uses only 0x0BCA, 0x0BDA, 0x008A, so 0xCA is untested in game [inferred]. Cannot be used as RealTree: .rtx is the sticking point.

## Q7 Visuals (all under tmp\derived\fc3-vegetation\png\)
- `contact_leaves_trees_all.png`, `contact_leaves_plants_all.png`, `contact_barks_all.png`, `contact_ground_grass_all.png`: contact sheets of the diffuse/normal/spec textures (alpha over green).
- `silhouettes_grass_plants.png` (10 grass/bush/fern/banana/cannabis/rice/bamboo meshes, 3 views, LOD tri counts) and `silhouettes_misc.png` (mangrove roots, felled palm, stumps, vines, cliff vegetation, billboard, citra base).
- `tex\<category>__<folder?>__<name>.png`: 142 textures at <=1024 px, e.g. `leaves_trees__vines_etc__billboards_jungle_a.png`, `leaves_trees__palm_coconut__coconut_hybridleaf_b.png`, `barks_official__burn_bark_d.png`.
RealTree trees cannot be rendered (no .rtx decoder); look at the billboard atlases for their appearance.

## Q8 Placement [decoded shape only]
Sectors are `worlds\fc3_main\levels\<level>\generated\worldsectors\worldsector_<n>.data.fcb` (a5, b0, b2, ... c3: 12 levels x 1024 sectors) plus `sector<n>.desc.fcb`, `sector<n>.srl` (1024 B, filled with 0x33) and `zonesector<n>.zsr` (4096 B, 0xFF filled) - fixed-size grids of the ground/zone type, not instance lists.
Trees placed by hand appear as ordinary CEntity records ("RT_SeaWeed_A_3") with a Graphic/realtree component whose string field holds the `.rtx` path (122 sector files name a realtree; e.g. rt_koa_bush_b, hy_cibotium_d x28 in the largest). There is no CCollectionComponent-style list in the sectors I looked at, and the grass scatter (the `low_*` meshes) isn't named in any sector, so the bulk scatter (probably paged terrain-vegetation data under unnamed/hashed paths, as in FC2 the paths are CRC keys) was NOT located. Not pursued further. [decoded for shape, inferred for the rest]

## Verdict inputs
- A base on FC3 assets is cheap for small stuff: ~100 usable low_* meshes (grass tufts, bushes, banana/fern-like plants, vines, dead brush, stumps) via from-fc3, but each needs xbm+texture work and the biome is Hawaiian.
- Trees/palms/large bushes are rtx v0x118: a decoder plus writing FC2's 0x88 layout (or RE of FC2 to accept it) is a big job; skeleton, leaf cards, and wind semantic differences untested.
- Nothing savannah or desert. For a savannah/desert vegetation, FC3 donors give only grass, palms, jungle plants, dead trees, and the technique.
