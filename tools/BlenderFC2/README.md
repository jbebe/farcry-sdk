# BlenderFC2

A Blender add-on for editing Far Cry 2 models. It reads and writes `.fc2model` **packs** — the
decoded form JackAll produces — and holds no Dunia format code at all.

That split is the design. JackAll owns every byte layout (`.xbg`, `.xbm`, `.xbt`, `.skeleton`,
`.mab`) and this owns what a scene looks like: parts, bones, materials, conventions, and what a
modeler is allowed to do. There is one implementation of each format, in one language, with the
corpus gates beside it — see [`tools/JackAll`](../JackAll/README.md) and
[`docs/docs/file-formats/`](../../docs/docs/file-formats/).

A pack arrives as JSON with flat float arrays, materials as JSON and textures as PNG. Nothing here
quantises, packs a chunk or hashes a name. See
[`.fc2model`](../../docs/docs/file-formats/fc2model.md).

## Getting a pack

```
jackall-cli fc2model export graphics/weapons/primary/ak47/ak47.xbg --game "C:\Games\Far Cry 2" --clips
jackall-cli fc2model export path\to\ak47.xbg          # a loose file, no install needed
```

`--clips` reads every animation bank in the install and carries the ones that name this model. It is
opt-in because it is the only part of an export that is not instant: nothing in a mesh names its
animation, so the only exact answer is to ask the banks. JackAll.App does the same from **Export as
.fc2model** on any `.xbg`.

Applying one back is **Apply .fc2model** in JackAll.App, which stages the changed files into the
workspace, or `jackall-cli fc2model extract` for a folder to drop into a mod layer.

## Layout

| Path | What it is |
|---|---|
| `addon/pack.py` | Reads and writes `.fc2model`: the manifest, the entries, and what may be edited |
| `addon/model.py` | The pack's mesh document as per-part meshes: node transforms, palettes resolved to bone names, flat arrays grouped into points |
| `addon/transform.py` | 4x4 helpers, so node world transforms need no `mathutils` |
| `addon/convert.py` | Every Dunia-to-Blender convention: winding, V flip, bone tails |
| `addon/import_xbg.py` | Builds the scene: parts, armature, rigid parts on their pivots, skin weights as vertex groups |
| `addon/materials.py` | Rebuilds the Generic shader as a node graph, the preview of a material's values |
| `addon/material_data.py` | A material's document held on the Blender material: its values, and what export writes |
| `addon/material_panel.py` | The Far Cry 2 panel in the Material properties, laid out by the pack's shader list |
| `addon/textures.py` | Which images export writes into the pack, at which game path and in which codec |
| `addon/rig.py` | The rig's bone parents, which the armature is built on instead of the mesh's — the knee fix below |
| `addon/import_mab.py` | Builds an Action from a bank, and marks what it attaches |
| `addon/export_xbg.py` | Writes edited geometry back into the pack, and appends a part it did not have |
| `addon/export_mab.py` | Writes an Action back into one clip of a bank, leaving the rest verbatim |
| `addon/rules.py` | What a model is allowed to be, with no bpy and no format constants in it |
| `addon/validate.py` | Runs the rules against a scene, through the code an export would take |
| `addon/motion.py` | How far each bone travels across the clips a pack carries |
| `addon/panel.py` | The sidebar: the model, the check list, the motion table, export |
| `tests/_corpus.py` | Where a test pack comes from, and the skip-when-absent helpers |
| `tests/blender_import.py` | Imports the AK-47 and a character inside Blender, headless |
| `tests/blender_export.py` | Exports back through JackAll and requires the shipped `.xbg` bytes |
| `tests/blender_anim.py` | Poses a character and a weapon, and reads the rotations and offsets back off the rig |
| `tests/blender_check.py` | Requires every rule to be silent on retail, then fire on exactly one violation |
| `tests/blender_write.py` | Rewrites one clip and requires every other clip in the bank to survive |
| `tests/blender_material.py` | Edits, copies and retextures a material and requires the game files JackAll writes from it |
| `tests/blender_transplant.py` | Rebuilds a weapon from a donated mesh with nothing but this add-on, end to end |
| `tests/render_preview.py` | Renders an imported model to a PNG, for looking at what the importer built |
| `open_model.py` / `.cmd` | Opens a pack, and optionally a clip, in Blender's UI; quoting-safe in cmd and PowerShell |

## What works

Importing a pack: parts, LODs, UVs, vertex colours, normals, an armature from the nodes, rigid parts
on their pivots, skin weights as vertex groups, and textures wired into the Generic shader graph.
Exporting edited geometry back, and adding a part the model shipped without — **Add as New Part**
marks a mesh, and export appends it with every part already there untouched. Loading any animation
bank the pack carries onto the rig, and writing one back. Checking the model against what the
format allows, from a sidebar panel, before the game finds out.

## Export

**File ▸ Export ▸ Far Cry 2 Model Pack (.fc2model)** writes the collection's parts back into the pack
they came from. The pack is edited, not rebuilt: nodes, materials, bone palettes, the LODs that were
never imported and every document not touched all survive, and **only an entry that actually changed
grows an `origin_sha256`** — which is what stops applying a pack from recompressing a texture nobody
edited.

The gate is that **an untouched export returns the shipped game file**, all the way round: Blender to
pack, JackAll to `.xbg`, bytes compared. It holds for the AK-47, the 37-part buggy and a skinned
character. `tests/blender_export.py` also moves a single vertex and checks that exactly one vertex
moves in the file, so a writer that quietly copied its input would fail.

**A part's topology can change.** Give a part more or fewer vertices and the tangent frame is
regenerated from the UVs — Blender's frame agrees with the file's convention, within 0.9 dot on 89 to
96% of retail vertices, the rest being the seam and smoothing differences any regeneration produces.
`tests/blender_export.py` subdivides a part from 805 vertices to 2,637 and checks the result.

Whenever geometry moves, each part's sphere and box are refitted, and so are the model's. Culling
reads them, so a stale one makes a part vanish in game. Every node's `extent` follows the model's
sphere, as its radius squared. Nothing is refitted when nothing moved, which is what keeps the
untouched round trip byte-exact.

What it cannot do yet:

- **Split UVs, normals or colours.** The format stores all three per vertex, not per corner, so a
  seam has to be a duplicated vertex. The first corner touching a vertex wins.
- **Remove a part, or add a node or a whole LOD tier.** Adding a *part* works — **Add as New Part**,
  and every shipped mesh takes one with its own parts unchanged. The other three have no
  scene-to-document path. JackAll can author a container from decoded content alone (3,133 of 3,133
  shipped meshes), so the format is not the blocker. An added part also lives only at the LOD it was
  added to, so it vanishes at distance.
- **Add a vertex component a buffer has no room for.** A second UV set on a part whose buffer carries
  one is dropped rather than invented.

The exception to "nothing here quantises" that is worth knowing: the file's normals are not unit
length, Blender normalises the ones it shades with, and re-encoding those would move about half of
them by one step. The original direction therefore rides along in an `fc2_normal` attribute, which
export prefers and falls back from when a mesh has been rebuilt.

## Animation

A pack's manifest indexes the banks it carries, so **Object ▸ Load Far Cry 2 Animation** offers them
as a list — name, length, rate and the bone the model hangs from — with no file dialog and no hunting
for a skeleton. Each bank shows under its folder, and the folder holding most of them, the model's
own, comes first: a MAC-10 pack carries 40 banks of its own beside 12 of a buddy's mercy kill.

**First frame only** holds every bone at the bank's first frame instead of playing it, for
animating from a pose: a bone left alone then writes back still, rather than keeping the motion
the bank had.

**A pack with clips also carries the body they pose**, so loading one gives the whole scene the bank
describes: the character's clip on the character, the weapon's on the weapon, and the weapon hanging
off the bone the bank's own tag record names. That is what a weapon animation has to be fitted to —
and skin, rather than bones, is what shows a hand clipping through a receiver. It arrives without
materials or textures, so it renders flat; `--no-actor` leaves it out.

**The body also brings the player's eye.** **Far Cry 2 ▸ Animation ▸ Eye view** looks out of an
`FC2 Eye` camera on its `Camera` bone, which first-person banks move with the head, so playback shows
the animation as the player sees it. It is 75° across, the retail `Camera.First` `fFOV` at the
default `gfx_widescreenmode`, and it matches the sight picture's eye to `6e-08` m. The face wraps
that bone, so the parts hanging mostly off `Head` are hidden until the view is left.

Four things a reader has to get right or the pose comes out mangled. They are why this file exists
rather than a generic JSON-to-Action script:

- **A bank is not one clip.** It carries one clip per skeleton taking part, so a weapon rig has to
  reach past the character's clip to its own. Which one is the clip whose tag record names the rig's
  root bone, else the first the rig's bone ids fit — not a position, which would silently mispose
  the model when it went stale. The ids alone are not enough: the map's bank holds the compass's
  3-bone clip ahead of the map's own, and both fit.
- **The mesh's bone tree is not the tree clips animate.** On `pelvis_ref` four bones differ: the
  mid-joint helpers `L/R Knee` and `L/R Elbow` hang off the `Pelvis` in the mesh but off the thigh
  and upper arm in the rig. Animate them on the mesh's tree and a knee helper stays by the hip while
  the leg swings, tearing the mesh into spikes. Reparenting keeps every head, tail and roll, so the
  bind pose is untouched; it takes the worst edge stretch around those bones from **10.5x to 2.5x**,
  which is less than the 5.3x the rest of the character reaches on the same sprint.
- **A rotation replaces the bone's rest rotation rather than adding to it**, so the pose bone gets
  `rest⁻¹ · clip`. The same holds for offsets, and since a pose bone's location is measured in its
  own rest frame, the offset is rotated into that frame before it is keyed.
- **A Dunia node points down its X axis and a Blender bone down Y**, so every bone is its node turned
  a quarter about Z. That aims each bone at the joint below it while keeping the node's own twist,
  where letting Blender aim bones at their children picks a twist of its own. The pose is worked
  out between nodes and carried across the turn, both ways. Every limb joint sits on its parent's
  axis to `1.5e-06` m, so the limbs are joined into chains that Blender's Auto IK drags: grab a
  hand with Auto IK on and the arm bends to follow. The spine, up to `2e-04` m off, stays loose, as
  do the twist and helper bones the engine derives and the two that translate.
- **Blender parents an object to a bone's tail**, so an attachment's parent inverse cancels the
  bone's length and its turn, and it lands in the node's frame, which is the one the clip is
  written in.

`tests/blender_anim.py` checks this from the other side: it evaluates the posed rig and reads each
bone's rotation and offset relative to its parent back out, requiring what the pack stores. Worst
difference across four clips is `5.0e-07` on rotation and `2.0e-07` metres on offset.

**Every bone of the rig is keyed at rest before the clip's keys go on.** As Blender ships, auto-keying
keys only channels that already exist, so a bone the clip leaves alone would otherwise never take a
key and hold any pose given it on every frame. **Only a bone the rig marks `animated_translation`
can be moved**: on `pelvis_ref` that is `Pelvis` and `Camera`, so an arm or a hand is placed by
rotating it, or by an IK constraint. Every other bone's location is locked, and the writer drops a
move on one. That keeps to how every shipped clip was made rather than to an engine limit: the
engine plays a translation on any bone a clip carries one for (see the `.mab` page).

**A character has no rig of its own.** 74 of the 78 skinned shipped meshes have no sibling
`_ref.skeleton` and share `characters\_common\pelvis_ref.skeleton`; it is the best name match for 70
of them and a tie for five, so `fc2model export --rig` names it rather than guessing.

Sixteen bones carry an orientation constraint and no clip ever keys them — those four helpers plus
twelve arm twists. Where the engine evaluates them has not been traced, so nothing here poses them
and they simply follow their parents. Reading them as world-space blends was tried and measurably
made the mesh worse, so it is not shipped.

### Writing one back

**Far Cry 2 ▸ Animation ▸ Write Animation** puts the armature's current Action back into the bank it
came from. The pose is sampled off the evaluated rig rather than read out of the F-curves, so a
constraint, an NLA strip or a driver all land in the file the way they look in the viewport, and an
IK chain is how a hand is placed. It is baked into the bank alone; the scene keeps its constraints
and its keys. `tests/blender_write.py` puts a Copy Rotation on a hand, writes, removes it and loads
the bank back: the hand lands within `3.6e-07` of where the constraint held it.

**An Action remembers its bank.** The dialog opens on it, and writing into any other bank is refused
unless **Into another bank** is ticked, which cuts or holds the motion to that bank's length.

**Only the clip that fits this model's rig is rewritten.** A bank holds the character's motion too,
and re-encoding that would quietly degrade the arms holding the gun a little more on every save. It
does not happen: an untouched clip carries its sections and its bone masks verbatim, so it goes back
byte for byte, and JackAll's own gate holds every one of the 4,436 shipped banks to that.
`tests/blender_write.py` checks it from outside — after rewriting the rifle's clip, **10,232 of the
10,240 bytes belonging to clips nobody touched are identical**, and the eight that move are the two
tag records' clip deltas, which have to move when a later clip changes size.

**Which clip fits is decided by the rig, so a character pack rewrites the character's.** An 8-bone
weapon rig skips past clip 0 to its own; a pack rigged to `pelvis_ref` lands on clip 0 — the arms and
hands. A weapon pack reaches the arms too: select the body it carries and write, and its rig lands on
clip 0 the same way. Edited arm motion is confirmed in game: the VSS Vintorez reload carries it.

**Only selected bones** preserves the rest of the clip. A rewritten bone gets a fresh keyframe set —
group boundaries plus whatever the tolerance keeps — so its entry changes even when the motion is
identical, and a whole-clip rewrite also adds an entry for every bone on the rig, including the
sixteen `pelvis_ref` bones the engine solves rather than reads. Selecting the bones you moved leaves
every other entry exactly as the clip held it, at the frames the clip itself keyed.
`tests/blender_write.py` rewrites one hand on a character clip and requires the other 54 entries back
unchanged, with no bone added.

That makes an *untouched* bone faithful, not a rewritten one. `import_mab` keys a bone only where the
clip does, and Blender joins those keys with a per-component curve while the engine slerps, so a
resampled bone picks up whatever the curve invented at the frames in between — on the shipped
character reload a whole-clip rewrite moves a thumb 0.74° and writes quaternions of norm 0.995.
Closing that means resampling with slerp on the way in, which is **not done yet**.

### Changing its length

**Far Cry 2 ▸ Animation ▸ Retime Animation** stretches a bank to a new end frame and loads it back
onto the rigs, so retime first and pose after. It has to be the whole bank: every clip in it shares
one timeline, each participant plays over a window of it, and its events fire at times on it. So
every clip is resampled, slerp for rotations and lerp for offsets, and every duration, tag window
and event time scales by the same factor. Constants and bone masks are untouched.
`tests/blender_write.py` doubles the rifle's reload and requires every clip, window and event to
double, with the arms at frame `2k` within `1.6e-05` of their pose at `k`.

A stretch is uniform, so the arms only speed up or slow down. For them to do more, pose the body
the pack carries and write it too. A single-pose bank has no length to stretch.

The MOVE graph's own copy of each clip's duration (`m_lastAnimDataDuration`) does not get in the
way: the engine reads it and throws it away. **Confirmed in game:** the AK-47's first-person reload
doubled to 5.13 s plays at half speed to its end, and the rifle cannot fire until it does. The
reload's gameplay events sit at a percentage of the animation, so they follow it.

Two layout rules the writer has to respect, and one choice it offers:

- Rotations are stored in groups of eight frames whose first frame always carries a key, so frames
  0, 8, 16 … are written whatever the tolerance says.
- Translations are dense and frame-major, so a moving bone gets a value on every frame. A bone the
  rig does not mark `animated_translation` gets none at all, because no shipped clip translates one;
  the engine would play it, but nothing here writes one yet.
- **Key every frame** stores the pose exactly. The default keeps a frame only where dropping it
  would move the bone further than the tolerance from the interpolation of its neighbours: on the
  rifle's reload that is 44 keys against 158, and the pose comes back within `8.3e-04` of a rotation
  and `1.2e-07` m.

A bank reads as `shared`, and that rule is too blunt for one — the rifle's reload counts three
users, two of them unnamed resources that load it rather than models that use it. The writer is safe
because of what it can change rather than because of a permission it was given.

## Running the tests

They need JackAll built and a Far Cry 2 install, because a test pack is built by JackAll rather than
checked in — a pack is a contract between two codebases, and a fixture written by hand would only
test this side's idea of it. Proprietary game content is never committed, so there is nothing to
check in either. Set `FC2_GAME` to point elsewhere than `C:\Games\Far Cry 2`; the scripts skip
cleanly when either is missing.

```
& "C:\Programs\Blender 5.2\blender.exe" -b --python tools\BlenderFC2\tests\blender_import.py
& "C:\Programs\Blender 5.2\blender.exe" -b --python tools\BlenderFC2\tests\blender_export.py
& "C:\Programs\Blender 5.2\blender.exe" -b --python tools\BlenderFC2\tests\blender_anim.py
& "C:\Programs\Blender 5.2\blender.exe" -b --python tools\BlenderFC2\tests\blender_check.py
& "C:\Programs\Blender 5.2\blender.exe" -b --python tools\BlenderFC2\tests\blender_write.py
& "C:\Programs\Blender 5.2\blender.exe" -b --python tools\BlenderFC2\tests\blender_material.py
& "C:\Programs\Blender 5.2\blender.exe" -b --python tools\BlenderFC2\tests\blender_transplant.py
```

To look at a model rather than assert about it — worth doing, since a part can sit in the wrong place
and still pass every numeric check:

```
"C:\Programs\Blender 5.2\blender.exe" -b --python tools\BlenderFC2\tests\render_preview.py -- <model.fc2model> out.png [--highlight <part index>]
```

To open one interactively, with the model already loaded — works the same in cmd and PowerShell:

```
tools\BlenderFC2\open_model.cmd ak47.fc2model
tools\BlenderFC2\open_model.cmd ak47.fc2model 0 reload
```

With no clip named it lists the banks the pack carries. Set `BLENDER` to point at a different
executable, or call Blender directly, which is the same thing without the wrapper:

```
"C:\Programs\Blender 5.2\blender.exe" --python tools\BlenderFC2\open_model.py -- <model.fc2model> [lod] [clip]
```

Avoid `--python-expr` for this: a one-line expression full of quotes and semicolons is tokenised
differently by cmd and PowerShell, and cmd will split it on spaces.

## Installing the add-on

Blender 4.2+ extension. `build.ps1` builds the zip with Blender itself, which validates the manifest
on the way. It finds Blender on PATH or under the usual install roots; pass `-Blender <path>` or set
`$env:BLENDER` if yours is somewhere else.

```
.\tools\BlenderFC2\build.ps1
```

Install the resulting `farcry2_formats-<version>.zip` from **Edit ▸ Preferences ▸ Get Extensions ▸
Install from Disk**. Import via **File ▸ Import ▸ Far Cry 2 Model Pack (.fc2model)**.

Plain `zip` on the folder does not work: an extension needs `register`/`unregister` at the zip root
beside the manifest, which is what the root `__init__.py` re-exports, and `[build]` in the manifest
is what keeps `tests/` and the command-line scripts out of the package.

**An installed extension shadows this working tree.** The add-on puts its own directory on
`sys.path`, so once it is installed, anything run inside Blender imports that frozen copy rather than
the files being edited. `tests/_corpus.py` evicts it, which covers every test script; `open_model.py`
does not, so rebuild and reinstall after changing code, or disable the extension while developing.

The manifest declares `SPDX:GPL-3.0-or-later`, the add-on's own `LICENSE`. Blender requires an
add-on built on its Python API to be under the GPL, so it stays out of the Tools License that covers
the rest of `tools/`.

## Materials

**Properties ▸ Material ▸ Far Cry 2**, and the **Material** panel in the 3D view's Far Cry 2 sidebar,
hold the material's own values, the same ones JackAll's editor shows: its name, its shader, and every property grouped the way the shader groups them. The pack's
`shaders.json` says what a shader takes; **Show every property the shader takes** lists the unset ones
with a **+** that adds one at the descriptor's default, and **×** drops one so the shader's default
applies. A texture slot takes any image the pack loaded, and its game path follows the image.

The values are what export writes and the node graph is a picture of them: an edit rebuilds the
graph, so rewiring the graph by hand changes nothing in the file. Export writes a material only when
its values differ from the pack's, compared as the float32 the file stores, so an untouched one is
never rewritten.

A weapon's or vehicle's condition overwrites a colour from its `Clean` and `Broken` twins, which sit
under it as indented rows. **Set Clean twins along** makes setting the colour set `Clean` too;
`Broken` is the worn look and stays as it is.

**A material the model shares is read-only.** Editing one would change every other model that draws
with it, so the panel greys it out and export refuses it. Whether a material is the model's own
comes from the pack: an export from JackAll.App, or one with an `xref` index built, counts users.

**Copy to a New Material** makes one of the model's own: the values the material holds now, at a
game path beside the model, drawing the selected parts that used the original. Export adds it to the
pack with an empty `origin_sha256` — it arrived with nothing — so JackAll writes it like any edit.

**A part draws with whatever material its slot holds.** Export writes the slot's material into the
part's cluster, adding it to the model's material list when the list lacks it, and does the same for
that part at every LOD not in the scene, wherever it drew with the old one — or the model would
change material with distance. A slot holding a plain Blender material, one with no game path, leaves
the part as it was, and Check says so. Mind `SCOPE_HI`: on a weapon it shares the body's material
and is the whole view while zoomed, so leave it unselected when copying the body's, and it keeps its own.

**A texture slot takes any image.** One the pack carried keeps its game path, and export writes it
back only when its pixels changed - painted in Blender, or the file edited and reloaded - with the
mip chain recounted if it was resized. An image from outside the pack gets a game path beside the
model, named after the image, and export adds it as a new texture: DXT1, or DXT5 where alpha carries
something, and a normal map swizzled the way the game reads one, X in alpha and Y in the colour. A
flat image in a cube-map slot, `ReflectionTexture`, is refused. A texture the model shares is
refused like a shared material.

A material at a path the game never listed has not been tried in game yet; a texture at one has.

## The viewport tells the truth

Warning that a channel is unsupported is only honest if the supported ones are visible, so the
material graph wires everything the format actually carries: the two tiling detail maps blended by
the mask, each tinted, the base tint lerp, the normal map through a Normal Map node (1,656 of 2,379
shipped materials carry one), the specular map inverted into Roughness with `SpecularPower` as the
floor (1,889 carry one), and vertex colour multiplied into both blend weights where
`VertexColorEnabled` is set (2,159).

Roughness is the one approximation. Blender has no `SpecularPower` and Dunia has no roughness, so a
bright specular texel becomes a smooth one — which is the difference between seeing a specular edit
and seeing nothing.

**Every node the importer makes carries an `fc2_slot` tag** naming the slot it stands for. That is
what lets the validator tell the graph it built from one a modeler rewired: without it, driving
Roughness from a specular map would make the plugin warn about every shipped material at once — which
is exactly what `tests/blender_check.py` caught the first time this was wired.

## Checking a model

**View3D sidebar ▸ Far Cry 2 ▸ Check** runs every rule against what an export would write, and lists
what it finds with a Select button that jumps to the object, vertex or material each one is about.
An **ERROR** blocks the export; everything else is a warning, because retail itself breaks plenty of
guidelines and refusing those would make the plugin wrong about the game it is for.

The gate that keeps it honest is that **every rule, warnings included, says nothing about a model
exactly as it shipped** — checked against the rifle, a 37-part vehicle and a skinned character.
Retail is the definition of valid, so a rule that fires on it is a wrong rule, and one wrong rule
blocking a legitimate export would destroy trust in the whole feature. `tests/blender_check.py` then
introduces one violation at a time and requires that exact code and no other.

What it catches today, all of it a silent failure otherwise:

| Blocks the export | Warns |
|---|---|
| an object export would skip | a corner that disagrees about UV, normal or colour, which the format stores per vertex |
| two objects claiming one part | a vertex in more groups than the buffer addresses |
| a part that draws nothing | weights that do not sum to one |
| a part moved in object mode, whose move export discards | a vertex no triangle uses |
| a part with no UV layer, or every UV at the origin | a texture resized, no longer a power of two, or over 2048 |
| a cluster over the triangle or palette ceiling | a material slot pointed somewhere the file ignores |
| a buffer over the vertex ceiling | the channels the format does not carry - metalness, roughness maps, emission, subsurface and the rest |
| an unweighted vertex on a skinned part | a model-owned texture set to tile |
| editing a file shared with other models | the `Weapon` shader having no albedo slot, with the working recipe |
|  | soft alpha in a slot whose codec stores one bit of it |

Each one names what to do instead.

The ceilings come from the pack's own `limits`, so there is no second place for them to drift. The
texture rules come from measurement instead: all 4,283 shipped textures in the graphics tree are a
power of two, none is larger than 2048, and the codecs are DXT1 (2,842), DXT5 (1,315) and DXT3 (124).
None of it is enforced by the tools - the block compressor pads an odd size rather than refusing - so
all of it warns.

## The motion table

**Far Cry 2 ▸ Animation ▸ Measure motion** reports, per bone, the worst rotation and translation
across every bank the pack carries. On the AK-47 that is `FRAME` at 0° over 0 m, `SLIDE` at 0.14 m
and `CLIP` at 45° over 0.39 m.

That is the single most useful thing the add-on can say to a weapon modeler and it is not guessable
from the mesh: the bone that does not move is where the body of the gun belongs, and one that swings
is a moving part. Put geometry on the wrong bone and the gun tears itself apart on the first reload,
which is otherwise a playtest discovery.

Bone to part is a name match, which holds for weapon rigs (`FRAME`, `CLIP`, `SLIDE`, `ACCESSORY`) and
is meaningless for characters.

## The sight picture

**Far Cry 2 ▸ Animation ▸ Sight picture** hides everything but `SCOPE_HI` and looks at what is left
from the player's eye. Press it again to leave.

`SCOPE_HI` is drawn *instead of* the rest of the model while the player is zoomed, not on top of it,
so a scoped weapon needs its optic built twice: once on `FRAME` for the ordinary view and once,
self-contained, on `SCOPE_HI`. That part therefore carries its own tube, its own lens and its own
reticle — on the Dragunov, five clusters and 2,232 triangles that no other view ever shows.

This is a view rather than a rule because the defects it catches are all legal files: geometry on the
wrong part, at the wrong position, or the wrong size. `docs/docs/modding/replacing-a-weapon.md` is
where those are written up, and it is the home for the game-side facts.

The eye is not guessed. An aim bank hangs the weapon off the character's `Camera` bone, so the
weapon's own root track inside that bank is the weapon measured from the eye; inverting it puts the
camera where the player's is — out of the weapon's own pack, with no character rig to pose.
`aimironcycle` is preferred over `aimcycle`, being the zoomed stance.

The lens angle is fitted to frame the part, **not** the game's zoom angle, which is nowhere in the
pack. What the view does reproduce exactly is the size of each piece against the others, which is
what a reticle scaled to the tube instead of to the camera gets wrong.

Only LOD0 carries a `SCOPE_HI`, so import at LOD 0 to use this.

## The end-to-end gate

`tests/blender_transplant.py` is the honest check on the whole toolchain: rebuild a weapon from a
donated mesh using **nothing but this add-on and stock Blender**, and require the result to reach the
game. Anything a run needs that reaches past `addon/` into a format is recorded as a gap and printed.

The run transplants a donor's geometry into all seven of the sawed-off's parts, leaves one
deliberately unwrapped, checks, acts on what the check says, exports, applies through JackAll,
re-packs the written `.xbg` and imports it again — then loads the shotgun's own reload onto it and
reads the motion table.

```
target: 7 parts, donor: 6 parts
transplanted 7 of 7 parts
check after the transplant: 1 finding(s), 1 blocking
   ERROR  uv.unwrapped   Every UV on 'FRAME_LOD0' is at the origin, so the whole part would sample one texel.
check is clear
applied: dlc1_sawedoff_shotgun.xbg, 579834 bytes
reopened: 7 parts, 8073 triangles
animation: 5 bones posed, 271 keys; 4 of 5 bones move
   dlc1_sawedOff_shotgun 107.6 deg  0.131 m
   CLIP                   70.5 deg  0.000 m
```

**No gaps.** For comparison, the first custom weapon that shipped took roughly twenty one-off
scripts, a trip outside the repo to convert a texture, and a working knowledge of chunk padding, bone
palettes, mip companions and the `Weapon` shader's missing albedo slot.

What the gate does *not* prove is that the result looks good — a numeric check cannot see a part in
the wrong place that still lands inside the model bounds, which is what `render_preview.py` is for.

## Conventions this file owns

Everything byte-level moved to [`docs/docs/file-formats/`](../../docs/docs/file-formats/). What is
left here is what a scene has to get right, and all of it is measured rather than assumed.

**Dunia and Blender are both Z-up, so geometry needs no axis change.** The file winds clockwise (D3D)
in 113 of 113 sampled meshes, so triangles are reversed on import, and V is flipped. Nothing rotates
the armature — the third-party importer's 180° Z rotation has no support in the data.

**A model's own texture is usually a mask, not its colour.** A Dunia surface is two shared tiling
detail maps blended by the green channel of a per-model mask, each tinted by its own colour, with the
blue channel choosing how far layer 1's tint moves from `DiffuseColorBase` towards `DiffuseColor1`.
The AK-47's `ak47_state01_m.xbt` is that mask; its wood and metal come from
`graphics\_textures\diffuse\`. Applying `DiffuseColor1` flat instead of lerping from the base leaves
everything washed out.

**A part with no placement node sits in the root's space**, not at the origin — every skinned part,
and any rigid one already modelled in place. Skipping the root transform drops a character through
the floor and turns it ninety degrees, which is exactly what the bounds check catches.

**A cluster's bone palette is what a vertex group has to resolve to.** A group naming a bone outside
the palette cannot be written, so export refuses rather than silently dropping the influence.
