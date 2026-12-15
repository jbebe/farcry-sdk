# FC2 grass: how it is drawn, and what a replacement vertex shader must do

Marks: [src] repo source file; [docs] a docs page; [labels] tools/JackAll/assets/fc2.shaderlabels.tsv (permutation labels, from the index, not seen drawing); [proto] Sep 2008 prototype source tmp/proto2008/shaders/engine/shaders/meta/mesh_grass.fx and .meta.xml (names match retail; not retail); [Ghidra Dunia.dll 0x..] / [Ghidra FarCry2_server 0x..]; [inferred]; [open].
Made 2026-12-15. Research only: no launch, no deploy, no edits. Companion to fc2-grass.md and fc2-fire-contract.md.

## 0. Bottom line

1. Screen-space passes that rasterise grass must all agree on a blade's place: the sun-lit pass and the spot/omni additive passes depth-test against the depth prepass (docs say the additive passes use depth-equal; Sky Overhaul's grass.fx repeats the engine's placement "instruction for instruction" so it lands on the depth the depth pass wrote). Moving blades (our turn, wind, feet bend, shrink) therefore needs the depth passes replaced too, or the lit passes drawn with a relaxed depth test. The linear depth feeds Sky Overhaul's AO, haze, shadows, so it must agree as well.
2. Sky Overhaul swaps the lit grass VS by hooking the engine's draw methods and calling `SetVertexShader` around the draw. It replaces exactly two engine objects (CRC of the bytecode `736F4429`, `50B69F13`); every other grass VS (unshadowed, spot, omni, bent, depth, shadow-map, every preset other than 4x MSAA + very high vegetation) passes through untouched.
3. A second plugin hooking the same draw collides: whoever is outer sees the engine shader; the inner one sees the outer's. One shader must carry both, owned by one plugin.
4. The grass instance stream has **no per-tuft yaw** (section 5). A "stored turn" cannot reach the VS; a per-tuft random turn must be derived in the VS from the tuft's position or wind weights.
5. Burn is not in the VS and not in the instance layout; it is applied on the CPU when the instance data is filled. The consumer was not found (section 4): [open].
6. Free vertex constants exist from c110 up (Sky Overhaul takes c110, c111). The player's feet are readable each frame with the Third Person plugin's mechanism; `CameraPosition` (c45) is not enough in third person.

## 1. Every pass that draws a grass tuft

One engine shader family: `Mesh_Grass` (prototype `mesh_grass.fx`), `INSTANCING` always, `BENT` for clusters with bend data, quality `GRASSQUALITYHIGH/CONSOLE/MEDIUM/LOW` by Vegetation preset (veryhigh/ultrahigh = HIGH, high = CONSOLE, medium = MEDIUM, low = LOW), `SAMPLES2/4` for MSAA, `RECEIVE_SHADOWS`, `ALPHA_TEST`. [proto .meta.xml lines 12-138; docs shader-objects.md; fc2-grass.md 3.3]. The constructor of the renderer (`CClusterRenderer`, Dunia.dll 0x103BC300) fetches the `Mesh_Grass` shader and the options `INSTANCING`, `SKINNING`, `SPU_GRASS`, `SPU_GRASS_TEXTURE`, `NEAR_GRASS`, `TBUFFER_INSTANCING` by name [Ghidra Dunia.dll 0x103BC300]; the last four are console/D3D10 options, not used on D3D9 [inferred].

Domains in the prototype (two): lit (`AMBIENT`, `SUN`, `OMNI`, `DIRECTIONAL`, `SPOT`, with or without `RECEIVE_SHADOWS`, `ALPHA_TEST`) and the depth family (`SHADOW`, `DEPTH`, `DEPTH_ENCODE`, with or without `ALPHA_TEST`). [proto]

| Pass | Vertex shader objects | Seen drawing grass? | Replaced by Sky Overhaul? | Must a new mesh with moved blades replace it? |
|---|---|---|---|---|
| Linear depth prepass (`DEPTH`, `DEPTH_ENCODE`), instanced, upright and `BENT` | named `.vso`, 39 of them bind WindSimParamsX + MeshDecompression without WorldMatrix; [labels] shows about 45 `mesh_grass · depth` objects, e.g. `shadernumber_6f18ee37` (HIGH instanced), `ccaf6ab0` (BENT HIGH instanced), `7550201a`, `d7355713` and the low/medium/high set `30982e87`, `8e0fb98e`, `42f8d19e`, `acf6becf` ... | yes, "the linear depth pass" [docs shader-objects.md] | no | **yes**: the lit passes test against it, and AO/haze/shadow effects read it |
| Near alpha-tested depth grass (`DEPTH` + `ALPHA_TEST`) | same family, alpha-tested variants | yes [docs] (the 39 named objects "draw grass only into depth: the linear depth pass, and its alpha-tested near grass") | no | **yes** |
| Sun lit, one shadow slice | unnamed `_unknown\736F4429` (PS `D26F57AE`, `B65F81B2` with alpha) | yes [docs] | **yes** (kind LitGrass) | yes (ours already) |
| Sun lit, cascades | `50B69F13` (PS `FA083E8F`) | yes | **yes** (kind LitGrassCascaded) | yes (ours already) |
| Sun lit, bent clumps | `0701D375` (PS `D26F57AE`) | yes | **no** (falls to kind Foliage, drawn by the engine) | yes: otherwise a bent clump is drawn by the engine's shader, billboarded, at the old blade positions |
| Lit without shadow | `A08FE8BF`, `7601537E` (PS `ABB7093C`) | yes | no | yes |
| Omni additive (depth test equal) | `05D4DC7E`, `94B54206` (PS `5D532300`) | yes (a few seconds after load at the player) | no | yes |
| Spot additive (depth test equal), upright and bent | `D6110861`, `DC1C293C` (PS `5D532300`, `8FE88A8C`); with the light's shadow `AFCC79D6` (PS `320F2CEC`, `E2CA3564`); other presets e.g. `270DCCA2`, `84DD1CBD` | yes | no | yes |
| Sun shadow-map caster (`SHADOW`, with `ALPHA_TEST`, `BENT`, instanced) | [labels] lists about 19 `mesh_grass · shadow map` objects, e.g. `shadernumber_66ba9b9d` (HIGH instanced), `f8289d00` (BENT HIGH instanced), `e6013f14` (alpha-tested BENT HIGH instanced) | **not observed**: the measured draw sets in the docs name only the depth and the lit passes. Whether grass casts into the sun's map is [open]. The permutations exist in the index [labels] | no | only if grass casts; shadows are cosmetic, a mismatch costs a shadow shape, not holes |
| Water reflection | no separate grass objects are named; the reflection renders the same families into its own target [inferred] | not checked | no | [open] |

Pixel shaders are not replaced by anyone and need no change (they read texture, light words, fog): `texture x (TEXCOORD1.rgb + TEXCOORD2.rgb x shadow)` [docs].

By preset: the shader permutation index follows MSAA and Vegetation. Sky Overhaul's `kNamedVertex` knows only the 4x-MSAA / veryhigh bytecode CRCs; at "2x MSAA / high" (CONSOLE) or other settings the two CRCs differ (docs: the spot pair is `270DCCA2`/`84DD1CBD` with multisampling off and low vegetation) so **Sky's grass swap does not engage there** [docs, src known_shaders.cpp]. A replacement meant for every player must classify by bytecode structure, not CRC. Sky Overhaul already has the building block `TurnsGrass()`: a `dp3` reading each of c32, c33 and c34 finds every grass VS regardless of settings [src known_shaders.cpp 161-187]. [docs shader-objects.md: 80 of the 2,844 D3D9 vertex shaders are spot passes, told by three more rules].

Names as Sky Overhaul identifies them: the 39 named grass depth objects by CRC list `kFoliage` (grass + leaves, 128 entries) in known_shaders.cpp; lit grass `736F4429`, `50B69F13` by `kNamedVertex`.

## 2. How Sky Overhaul replaces the grass VS, and how a second plugin collides

### 2.1 The mechanism [src]

- Hook: not `CreateVertexShader`, not `SetVertexShader`. It hooks the **engine device's two draw methods** (`__thiscall` wrappers, Dunia.dll via `FCSE::Uplay(0x00423AF0)` indexed and `0x00423A70` plain, with a pattern fallback), through `FCSE_PluginAPI::Hook` [src engine/dome_draw.cpp 20-37, 381-410]. Each wrapper first calls the engine's constant flush (`g_flush(device)`), so the constants of this draw are already on the device when our detour reads them.
- Classification: `KnownShaders::VertexBound(device)` reads the bound vertex shader, gets its bytecode with `GetFunction`, takes `FCSE::Crc32` over the tokens, and caches the result per shader pointer. CRC hits in `kNamedVertex` give kinds `LitGrass`, `LitGrassCascaded`, six leaf kinds; a CRC in `kFoliage` (sorted list of 128) or `TurnsGrass(tokens)` gives `Foliage`; else `Other` [src known_shaders.cpp 82-91, 189-205].
- Swap: `DrawFoliage` (dome_draw.cpp 229-250): picks our shader (`Replaced` table in foliage.cpp, created lazily with `CreateVertexShader` on the same device, released on device reset), `GetVertexShader` (to restore), `GetVertexShaderConstantF(110, ...)` (to restore), `SetVertexShader(ours)`, `SetVertexShaderConstantF(110, parameters, 2)`, the engine draw, then restores constants and the engine's shader. Only kinds `LitGrass`, `LitGrassCascaded` and the six leaf kinds are replaced (`vertex != Other && != Foliage`).
- Constants it relies on: all the engine's own registers, as the engine left them, read by name from the compiled shader: `ViewProjectionMatrix` c4, `GrassCylindricalBillboardMatrix` c32-34, `CameraPosition` c45, `FogColorVector` c48, `FogValues` c51, `FogHeightValues` c52, `WindSimParamsX/Y` c65, c66, `ShadowProjectionMatrix` c71-73, `MeshDecompression` c74, `LightColor` c75, `LightDirectionWS` c76, `ShadowEdgeFade` c77, `ShadowFade[2]` c78-79, `SkyColor` c80, `DiffuseTiling1` c81 (cascaded variant lighting registers; the shadowless pair shifts light/sky to c72-74) [src grass.fx 7-22, docs shader-objects.md 159-164]. Its own: c110 `Grass` (root shade, side light, sheen, glow), c111 `GrassSheen`, set per draw from `Tuning::Current()` [src foliage.cpp 61-66, dome_draw.cpp `kOwnParameters = 110`].
- Build path: CMake in mods/sky-overhaul/CMakeLists.txt line 80-81 compiles `grass.fx:MainVS` and `grass.fx:CascadedVS` with `fxc /T vs_3_0` into `generated/grass_vs.h`, `grass_cascaded_vs.h` (byte arrays `g_grassVertexShader`, `g_grassCascadedVertexShader`); the include files `foliage.inc.fx`, `shadows.inc.fx` etc. are tracked as dependencies (lines 91-97). foliage.cpp includes the headers and creates the shader through `SkyOverhaul::Shader<IDirect3DVertexShader9>` (src engine/shader.cpp). Generated headers are in mods/sky-overhaul/out/build/x86-release/generated.
- The enabling setting is a choice `OnGrassChanged -> Foliage::SetGrass(value->asChoice == 1)` [src main.cpp 147-149]; the draw hook is installed once at load.

### 2.2 What a second plugin takes

To install its own grass VS, Vegetation Overhaul needs: the same hook point (the engine's two draw wrappers; addresses and patterns in dome_draw.cpp), the bound-shader classification (copy `TurnsGrass` or share the module), a `CreateVertexShader` from a header built by the same fxc step, and constants set through `SetVertexShaderConstantF` before the draw. FCSE lets a second plugin hook the same function: "both hooks run, the one loaded last first" [FCSE CHANGELOG.md line 74]; the patterns skip the first six bytes so a hook another plugin placed there does not break the scan [src dome_draw.cpp 30-31]. The plugin load order is directory enumeration order, not guaranteed alphabetical [FCSE README line 417].

Collision: the outer hook sees the engine's shader and swaps it; the inner hook then sees the outer's shader, whose CRC is unknown to it. Concretely:
- Vegetation outer, Sky inner: Sky's `VertexBound` classifies our shader as `Foliage` (it has the dp3 against c32-34 if our code keeps them) or `Other` and does nothing: grass loses Sky's lighting unless our shader carries it. Sky's `SolidDepth`/`RainCover` hooks still run.
- Sky outer, Vegetation inner: Vegetation sees Sky's shader, not the engine's; it cannot find the engine's CRCs and also cannot get the engine's bytecode back.
- Both swap the same `GetVertexShaderConstantF(110)`; our constants must not overlap c110-c111.

Combining options [inferred]:
- (a) One shared include: move the light of `grass.fx` (functions `Place`, `Wave`, `Light`, `Shadowed`) and `foliage.inc.fx` into a file both plugins compile from (a copy in each repo directory or a shared `mods/shared/shaders/`), with Vegetation's `grass.fx` adding the placement changes before calling the light. The plugin that is outer swaps; the other must not run on grass. Best done by making Vegetation the owner and Sky defer: Sky's `OnGrassChanged` is the user's switch, so when Vegetation loaded and the grass swap is on, Sky leaves grass alone (it already passes on a shader it does not know). Sky's light tuning (`grassRootShade` etc.) would then need an API: Sky exports `GetGrassTuning` through FCSE's plugin exports, or Vegetation reads Sky's ini. [open: no inter-plugin API pattern was found in the repo for this; FCSE exposes loaded plugin names in load order, plugin_loader.h].
- (b) One plugin compiles two variants of the one shader (with and without Sky's light) and picks at runtime.
- (c) Sky Overhaul exports `SetGrassShaderProvider(fn)`; Vegetation registers the provider; Sky's `DrawFoliage` calls it for every grass kind (needs every grass kind classified, not two).

Whichever is chosen, the swap belongs in **one** place that knows every grass kind (section 1). Sky's hook is the existing place; the minimal change on its side is "classify more kinds and ask a provider".

## 3. Feeding the player's feet into the shader

### 3.1 Free vertex constant registers

Used by the engine's lit grass VS: c4-c7 (view-projection), c32-c34 (billboard), c45 (camera), c48 (fog colour vector), c51 (fog values), c52 (fog height), c65, c66 (wind), c71-c81 (shadow projection, decompression, light, shadow fades, sky colour, tiling) [docs 159-164, src grass.fx]. The depth VS binds the same wind/decompression (and fewer others). Sky Overhaul adds c110-c111 and states 110 is "above every register the engine's lit grass and leaves read" [src dome_draw.cpp 92-94]. D3D9 vs_3_0 has 256 float constants. So **c112 upward is free for a new owner** (e.g. c112-c127: feet + trail), and anything in c82-c109 that no engine grass object reads [inferred; only the lit objects were mapped, not every depth variant]. The depth objects need a check before using a low register for them [open, cheap: `D3DXGetShaderConstantTable` on the 45 depth objects].

### 3.2 How plugins set their own constants today [src]

All by `device->SetVertexShaderConstantF(reg, data, count)` at the engine draw detour, then restoring the engine's values:
- Sky Overhaul: `DrawFoliage` (dome_draw.cpp 243-247) saves c110-c111 with `GetVertexShaderConstantF`, sets, draws, restores; the fog tint (engine/fog_tint.cpp 40) and rain (rain.cpp 296-338) set their own register ranges.
- Aiming Overhaul: `engine/weapon_draws.cpp` 211, 324: rewrites the engine's own register `kPlacingRegister` (4 rows, the projection) around weapon draws and restores it.
- Because the engine filters redundant constants via its own flush (`g_flush(device)` runs first), constants we leave different must be restored, or the engine's cached copy no longer matches the device; always save/restore.
- A non-per-draw constant (our feet) can be kept in a global and written in the same detour; the draw is the only place where the right shader is bound.

### 3.3 The player's feet each frame [src]

The mechanism exists: Third Person's `Shadow::Update(pawn)` runs once a frame on the game thread (hooked gameplay input pass, `Pawn::Install(tick)`), takes `Pawn::Entity(pawn)` and `Pawn::Place(entity)` = the entity's world matrix translation (matrix at entity `+0x30`, place at floats 12-14), published through a `Seqlock<Feet>` to the render thread, where it is read in the sky-pass hook [src mods/third-person/src/shadow.cpp 173-181, engine/pawn.h 99-106]. The Third Person code calls it "feet" and uses it to draw the player's shadow on the floor, so it is the standing point. It is zero-cost and thread-safe; the same pattern fits our plugin. Aiming Overhaul and DevTools have their own pawn readers (aiming-overhaul/src/engine/pawn.*, DevTools/src/engine/pawn_tick.*). Vegetation Overhaul would take its own copy (no shared module exists; binding rules are in tools/FCSE/include/README.md, Dunia bindings).

`CameraPosition` (c45) alone:
- First person on foot: horizontal position is the player's up to head lean (Aiming Overhaul's lean moves the camera sideways about 0.2 m [inferred]); height is the eye, 1.6-1.7 m standing, lower crouched or prone. A foot position could be derived (xy of eye, z from the terrain under it) but crouch and prone shift the vertical.
- In a vehicle: camera at the seat. The car's own `CGrassDisplacementComponent` bends the grass; the player's feet do not bend. Our shader would have to switch the foot bend off while the player is seated (`Pawn::Vehicle`/`OnFoot`) [src pawn.h 108-113].
- Third Person's over-the-shoulder / chase camera [src mods/third-person]: camera 1-3 m behind and above the player; c45 is not near the feet. **A real feet position is needed**; it must also track the player's body, not the camera.
- Springing back needs history: a stateless VS cannot spring. Pass a short trail of recent feet positions with their ages (e.g. 8 to 16 `float4` with xyz and time since) so the blade relaxes as a function of the time a foot has been near it. The same constants serve other walkers (AI, animals) if wanted. [inferred design]

## 4. Burn

### 4.1 What is known

- Data: `CClusterBurnData` = one float per tuft, handle at `CSceneClusterData +0x1C`; created on first fire by `CSceneClusterData::CreateBurnData` (FarCry2_server 0x09747880, decompiled: sizes the vector to the cluster's tuft count `+0x14`, fills each with `0x3F800000` = 1.0f; only caller `AddGrassCluster` 0x08B3FED0). Written by `SetBurningGrassState` (0x08B40370) and `UpdateBurningGrass` (0x08B3F960); read in the server by `InHighGrass` (0x0883E450 region, 0x093B1DB4) for stealth. Same pattern for `CClusterBendData` (`CreateBendData` 0x09747510, callers the three `DisplaceGrass` 0x094D4C70, 0x094D5930, 0x094D6120). [Ghidra FarCry2_server]
- The container of burn data is a global `CSceneObjectContainer<CClusterBurnData>` at server 0x0A4EF6C0; xrefs: `SetBurningGrassState`, `UpdateBurningGrass`, `InHighGrass` (two copies), `Reset`, `DestroyBurnData`, `CreateBurnData`, static init. No renderer consumer is in the server (no renderer in it). [Ghidra FarCry2_server]
- In Dunia.dll the symbols are absent. RTTI strings: `CClusterBendData` 0x10E55004, `CClusterBurnData` 0x10E55018 (the class-info table entry at 0x10E5505C references the burn one), but no code xref reaches either string; neither a function named "Burn" nor "Cluster" exists in the stripped name table [Ghidra Dunia.dll].
- The renderer: `CClusterRenderer` (Dunia.dll 0x103BC300 constructor; vtable 0x10E4998C; string `CClusterRenderer::CreateInstancingRenderJobs` at 0x10E49990) runs jobs named `CClusterRendererBatchBuildJob` (0x10E49814), `CClusterRendererMergeBatchesJob` (0x10E49840) and **`CClusterRendererFillInstanceDataJob`** (0x10E4986C). Instance data is therefore filled by a CPU job per batch, in a 32-byte record (section 5). [Ghidra Dunia.dll]
- The VS has no burn input: neither retail `grass.fx` (Sky Overhaul) nor the prototype's `GetGrassInstanceData` has a burn term; no other named `Mesh_Grass` input does either [src, proto].

### 4.2 What it means [inferred; consumer not located]

The burn float is consumed by the fill job (or the batch build job) before the draw. What the CPU does with it is [open]: candidates are (a) scale the height word (`Color.w`, the "Scale" the VS multiplies into `position.z`), (b) darken the colour word (`Color.rgb`), (c) drop the tuft from the batch. The instance record has no other free field to carry a burn value (section 5), which makes (a), (b) or (c) the only ways, and (a) fits the stealth reading "a burnt tuft is no cover". The VS cannot tell burn from a natural dark, low tuft. The cheapest way to settle it is one burn test and a draw-record: with a flamethrower on a savannah patch read the instance buffer (or the VS inputs) before and after, from a plugin hook at the draw wrapper, comparing `Color.w` and `Color.rgb` of an instance as the fire passes [open; needs a game run].

### 4.3 What our VS must preserve

Whatever the CPU writes comes in the same inputs as today: `clumpColour.rgb` (colour) and `clumpColour.w` (height scale), and the instance's presence in the batch. So the VS must (1) use `clumpColour.w` as the tuft's height multiplier on blade height exactly as `p.turned.z *= v.clumpColour.w` does, and keep the colour term `clumpColour.rgb x vertex colour x 4`; (2) not add a floor under the height scale (burnt = 0 must collapse the tuft); (3) not replace the colour term by its own; (4) handle a height scale near 0 without NaN (the engine's `sqrt(|turned|^2/|swayed|^2)` already divides by `|swayed|`; keep a guard). Since the instance count is per tuft, **heavier tufts do not need more instances**; they all scale together by the same word. Fire, stealth ("no cover once burnt") and respawn are server-side and need nothing from the mesh [fc2-fire-contract.md].

## 5. Instancing and per-tuft data

### 5.1 How a cluster is submitted [Ghidra Dunia.dll, proto, docs]

- One instanced draw per (cluster batch, LOD mesh, material). The mesh geometry is stream 0, bound with `D3DSTREAMSOURCE_INDEXEDDATA | count`, the instance records in a second stream with `D3DSTREAMSOURCE_INSTANCEDATA | 1` [docs presentation-and-input.md 527-531: "draws with `D3DSTREAMSOURCE_INDEXEDDATA` set on stream 0 covered 25 to 45%"]. Our detour can read the engine's state at the draw with `GetStreamSourceFreq(0, &f)`, `GetStreamSource(1, ...)` and `GetVertexDeclaration` [D3D9 API, inferred usable].
- The renderer's instance layouts: the constructor stores two element tables with a stride of 0x20 (32 bytes) each: `param_1[0x18] = 0x20; param_1[0x19] = 0x10F95F28` and `param_1[0x1A] = 0x20; param_1[0x1B] = 0x10F95F60` (code at 0x103BC53F, Ghidra Dunia.dll). The tables are `(name pointer, type code)` pairs ended by `(0, 14)`:

| Table | Elements, in order | Use |
|---|---|---|
| 0x10F95F28 | `InstancePosition` (type 2), `InstanceSinCos` (9), `InstanceColor` (4), `PaddingAttribute` (4), `InstanceAmbientColor1` (4), `InstanceAmbientColor2` (4) | the stored tuft record layout and the layout for every non-grass cluster (rocks and other scatter). `InstanceSinCos` is the tuft's **yaw** |
| 0x10F95F60 | `InstancePosition` (type 10), `InstanceColor`, `InstanceGrassWindParamsX`, `InstanceGrassWindParamsY`, `InstanceAmbientColor2`, `InstanceGrassRotMatrixI`, then `(0, 14)` | the **grass** instance layout; `InstanceGrassRotMatrixJ/K` and `InstanceGrassNormal` are strings next to them (0x10E49950, 0x10E49938, 0x10E49924) for the non-instanced (uniform) variants |

  The type codes (10 for position here, 2 in the other) are not decoded [open]; the VS reads them as `SNORM`: position xyz are fractions of a 5120 x 5120 x 256 m box and w the ground normal x (SHORT4N, 8 bytes) [src grass.fx, proto `COMPRESSED_INSTANCEPOSITION`, TBUFFER buffers `R16G16B16A16_SNORM`], and the four-byte fields `R8G8B8A8_UNORM`. 8 + 5 x 4 = 28 bytes, so 4 are padding in 32.
- Mapping to the VS inputs (the retail `Vertex` struct in grass.fx and the proto's `GetGrassInstanceData`):
  - `InstancePosition` -> TEXCOORD2 `clump` (xyz box fraction x2-1; w = ground normal x);
  - `InstanceColor` -> COLOR1 `clumpColour` (rgb ground colour; **w = height scale**);
  - `InstanceGrassWindParamsX` -> TEXCOORD3 `windX` (4 weights, x2-1);
  - `InstanceGrassWindParamsY` -> TEXCOORD6 `windY` (xy: wind weights; zw: bent clumps' rotation row J.xy);
  - `InstanceAmbientColor2` -> TEXCOORD5 `sky` (rgb sky occlusion; **a: rotation row J.z** for bent clumps);
  - `InstanceGrassRotMatrixI` -> FOG-semantic `ground` (xyz: rotation row I for bent; **w: the ground normal y and the bend factor**).
  - [src grass.fx 35-51, proto lines 281-312]. Upright VS use none of the rotation fields.
- **Per-tuft wind phase**: wind weights `windX` (4) and `windY.xy` (2) are per instance: where the CPU gets the six numbers from is [open] (fc2-grass.md 4.4); the only free per-tuft identity is the position itself.
- **Per-tuft yaw does not reach the VS.** The grass layout has no `InstanceSinCos`; the retail VS has no yaw input. Rotation fields I/J/K exist for bent clumps only, built by `CDisplacementSphere::DisplaceGrass` (matrix as 6 bytes). What the fill job writes into `RotMatrixI`, `WindParamsY.zw` and `AmbientColor2.a` for an **upright** tuft is [open] (identity most likely; note that `K.z` is the bend coefficient `coefBent = saturate(K.z)` in the BENT variant, so identity gives 1 = unbent); whether the stored `InstanceSinCos` is merged into them was not traced. Plan for a random turn per tuft: derive it in the VS from the tuft's position fractions (`hash(clump.xy)`), which is stable per tuft, or from `windX`.
- **Per-vertex mesh data**: the mesh stream carries only `POSITION` (int16, decompressed `pos * c74.y + c74.x`; `float4`, w unused by the retail VS), `TEXCOORD0` (int16 uv, `* c74.w + c74.z`, times `DiffuseTiling1`) and `COLOR0` (4 bytes: rgb 0.5 grey, a = wind weight) [src grass.fx 13-17, 35-51; the mesh vertex declaration itself was not read from the device, [open]]. So **authored per-vertex data reaches the VS only through** (1) `COLOR0.rgb`, now a constant grey that the lit VS multiplies by 4 into colour (we replace the lit VS, so it can carry a blade phase or "drop distance" if the depth VS ignores it; the depth passes' use of COLOR0 is unknown), (2) `COLOR0.a` (wind weight, used for the wave brightness; the offset itself uses height), (3) position `w` if the xbg vertex format and the engine's declaration keep a fourth component (not checked), (4) uv (cards need it). Everything else must be derived from position.

### 5.2 Where LOD is chosen

- LOD is chosen on the CPU, before the draw: instances are sorted into per-LOD batches (`CClusterRendererBatchBuildJob`, `MergeBatchesJob`) and each batch is drawn with its LOD mesh. Our VS sees only the vertices of one LOD and the instance record; it is **not told which LOD it draws** [inferred from the job names and the instanced draw].
- The switch distances are the xbg's own LOD `distance` values (savannah a: 18/36/60/96/144/240 m) scaled by the render config (`ClustersLodScale`, `LodScale`, `KillLodScale`; fc2-grass.md 3). The formula and the per-tuft or per-cluster choice are [open]: no consumer was found (the registration is at Dunia.dll 0x103F56E0 `CRenderGeometryConfig::RegisterProperties`). A VS that shrinks blades before a switch needs the real switch distance; get it by a run: from our draw hook log `(distance of the instance to the camera, index count of the LOD)` per instanced draw, which gives the real thresholds per preset in one pass. The VS has `CameraPosition` and the tuft position (`clump` x box) so it can compute the tuft's distance exactly as the engine's `p.distance` does (`length(CameraPosition - (clump*box + turned))`, per vertex) [src grass.fx 90-92].
- If the engine picks by cluster distance rather than tuft distance, tufts near the 16 m cluster boundary switch together; shrinking by per-tuft distance would still hide the swap approximately [inferred].

## 6. Vehicle bend (BENT / CClusterBendData)

- Data on the CPU: `CClusterBendData` 8 bytes per tuft: a 6-byte rotation (rows I and J as bytes `*0.5+0.5`) and the strength `~t` in the alpha; created per cluster by each `CDisplacementSphere/Segment/Quad::DisplaceGrass` (FarCry2_server 0x094D4C70, 0x094D5930, 0x094D6120; `CreateBendData` 0x09747510); if `bBreaksGrass` and `t > 0.75`, the tuft stays flat [Ghidra FarCry2_server, fc2-grass.md 6.1].
- On the GPU: the same instance record. `RotMatrixI.xyz` (the FOG-semantic input), `WindParamsY.zw` + `AmbientColor2.a` (J), K = I x J, and `BendFactor` = `RotMatrixI.w`. The VS variant `BENT` is selected for the draw of a cluster batch that carries bend data (shaders `0701D375` lit sun, `D6110861`/`DC1C293C` spot, the `... BENT ...` depth and shadow objects). [proto lines 281-312, 467-500; docs shader-objects.md 119-122]
- What the bent VS does [proto]: `coefBent = saturate(K.z)`; wind offset `*= coefBent^2`; lerp the position to `mul(positionMS - (x, y, 0), rotMatrix) + (x, y)` by `weight.y = saturate((z - 0.2) / 2 * 6)`; `z -= 0.5 * saturate(-K.z)`; colour `*= coefBent * 0.25 + 0.75`; wave `*= coefBent`.
- Our VS must therefore (1) read the same inputs (same Vertex struct: `FOG`, `TEXCOORD3/5/6`), (2) run the bent math **instead of** or **after** our feet bend, as the same blend with `weight.y`, (3) be drawn for the bent objects too, and the plain VS must not be bound on a bent cluster batch (the engine binds the `BENT` objects for these draws and a plugin has to recognise them: `0701D375` etc. are not in Sky's `kNamedVertex`).
- Open: the sphere radius field of a player primitive (fc2-grass.md 6.1), whether `DisplaceGrass` ever runs per frame for a walking player; with our own feet bend in the VS the player needs no `CGrassDisplacementComponent` at all, so this is only an alternative.

## 7. Open and cheap to settle

1. Burn consumer (section 4.2): one game run with an instance-buffer or VS-input capture at the draw hook while grass burns; or find the fill job's body: start at the constructor's registration calls `FUN_103BACF0/103BAD80/103BAE10` (job registrars, 0x103BC300) and the job vtables at 0x10E497E4 (`CClusterRendererFillInstanceDataJob`) and 0x10E49834 (`MergeBatches`); the work function is in the vtable entries not yet decompiled (0x103B8A70, 0x1027B760, and the callbacks `LAB_103B8BC0`, `LAB_103B95B0`, `LAB_103B8C10`, `LAB_103B8C30` which Ghidra has not created as functions).
2. Retail per-pass objects at every preset: only the 4x/very-high CRCs are named; build the set by `TurnsGrass`-style bytecode classification, then run `D3DXGetShaderConstantTable` for the 45 depth objects and the 19 shadow-map objects to check registers (are c110-c127 free there) and to see what each reads from COLOR0.
3. Does grass cast into the sun's shadow map (the shadow-map objects exist in the index; not observed drawing): one run with a draw log by VS class and render target.
4. Is the sun-lit pass depth-equal (the additive passes are; the docs say "lands on the depth the depth pass wrote" for the lit pass): read `D3DRS_ZFUNC` at the draw.
5. The type codes of the two element tables (10 = SHORT4N?, 2 = ?, 9 = ?) and whether the xbg vertex format has a fourth position component the VS sees.
6. The real LOD switch distance per preset (section 5.2): a distance-versus-index-count log.
7. The writer of `WindSimParamsX/Y` and how the six per-tuft wind weights are chosen (fc2-grass.md 4.4).
8. What the fill job writes into the rotation fields for upright tufts, and whether the stored yaw is merged into them.
