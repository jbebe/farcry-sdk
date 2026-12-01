# VSS Vintorez

Replaces the single-player **Dart Rifle** with a VSS Vintorez: the VSS's mesh on the Dragunov's
skeleton and animation set, semi-automatic, ten-round magazine off the sniper ammo pool.

**Status: complete and confirmed in game** — mesh, LOD tiers, textures at retail's own tier, a worn
appearance that grimes as the weapon degrades, the steel's cube-map reflection and the wood's grade,
the weapon on the ground, the muzzle socket, icons, name, and jam/break behaviour. The shot sound is
replaced but **not yet confirmed in game**. See [what is left](#what-is-left) and
[deliberate, not missing](#deliberate-not-missing).

The procedure this mod was built by is written up in
[replacing an existing weapon](../../docs/docs/modding/replacing-a-weapon.md) and
[texturing a replaced weapon](../../docs/docs/modding/texturing-a-weapon.md). This README is the
mod; those pages are the method.

## What it changes

Twenty-three files, plus seventeen MOVE fragments and one localization patch per language. Most are
overrides of paths that already exist. Two are at paths invented for this mod, and they need
different treatment:

- `vss_worn_c.xbt` loads from `patch.dat` with no hashlist and no `depload` entry — a texture reached
  through a material that is itself listed needs no registration.
- the reload clip does not. An animation at an unlisted path never plays, so it is registered under
  the `dragunov` animation package — the one `sPartName` names — by the two `_depload.dat` fragments
  below. See [depload](../../docs/docs/file-formats/depload.md#animations-are-not-like-textures).

```
mods/graphics/weapons/special/dart_rifle/dart_rifle.xbg     the VSS, all five LOD tiers
mods/graphics/weapons/special/dart_rifle/dart_rifle.hkx     the Dragunov's collision shape
mods/graphics/weapons/special/dart_rifle/dart_rifle_state_01.xbt   the albedo, + _mip0
mods/graphics/weapons/special/dart_rifle/dart_rifle_state_02.xbt   the control map, + _mip0
mods/graphics/weapons/special/dart_rifle/vss_worn_c.xbt     the worn control map, a new path
mods/graphics/_materials/FBOIVIN2-M-2007050162241150.xbm    DART_RIFLE_PASTIC, repointed
mods/ui/textures/hud/icons_weapons/hud_icon_sniperdart.xbt  the HUD and bazaar icon
mods/ui/textures/guns/gun_icon_sniperdart.xbt               the multiplayer weapon select
mods/languages/<language>/oasisstrings.fragment.xml         the name, ten strings x 11 languages
mods/graphics/characters/.../vss_vintorez/...vssvi_i1.mab   the reload, at a new path
mods/graphics/move/movemgr.bin/Pawn_Generic_*_v39.*.xml     17 MOVE fragments, clips repointed
mods/soundbinary/004bf5e9.spk                               the shot, first person (stereo)
mods/soundbinary/004bf5eb.spk                               the shot, third person (mono)
mods/worlds/world1/generated/entitylibrary.fcb/...          four archetype fragments
mods/worlds/world2/generated/entitylibrary.fcb/...          the same four, per world
mods/worlds/world1/generated/world1_depload.dat/dragunov.3882209901.xml   registers the clip
mods/worlds/world2/generated/world2_depload.dat/dragunov.3882209901.xml   the same, per world
```

The name and the icons are bound by name in `engine\gamemodes\gamemodesconfig.xml`, so both are
replacements of what a name points at rather than config edits. The bazaar name is **not**
`sDisplayName` — it is `nameOasis="WEAPONBAZAAR_DART_RIFLECRATE_NAME"`, resolved against
`oasisstrings.rml`. All eleven shipped languages carry the same ten strings and all eleven are
renamed: "VSS Vintorez" is a proper noun in every one of them, so only the grammar around it moves.

The four entitylibrary fragments are the weapon, its stats, and the two pickups. **The pickups carry
their own part lists**, so until they were rebuilt from the Dragunov's the weapon on the ground had
no barrel at close range and grew one back at distance — LOD1 and below fold `ACCESSORY02` into
`FRAME`.

**The MOVE edit ships as fragments, not as the graph.** All 81 changed clip references sit in
branches the graph pins to `EquippedWeapon == 39`, so the mod stages those branches and nothing else:
17 files, 265 KB, against the 1.8 MB `movemgr.bin` this used to ship whole. Every filename ends
`_v39`, so a mod retargeting a different weapon cannot collide with it — where two whole-file copies
of the graph would have silently overwritten each other. The names say which states they are
(`Pawn_Generic_Reload_ch17_v39`, `Pawn_Generic_Draw_ch18_v39` — the draw is gated on *DesiredWeapon*,
the weapon being switched to), and the number after each one is what actually binds. Regenerate them
with
`jackall-cli move fragments <edited.bin> --base <retail.bin> --out <dir>`, and check a set against the
binary it came from with `move assemble … --expect`.

The two `depload` fragments each add one line: the reload clip's `CPathID` as a `CAnimationResource`
child of the `dragunov` package. Without them the clip is in `patch.dat` and referenced by
`movemgr.bin`, and still never plays — the weapon enters the reload state and stays there. The
package is `dragunov` because that is what this weapon's `sPartName` is; `dart_rifle` would be
accepted and do nothing.

**The shot sound replaces banks, not ids.** The archetype's `Sounds` block is untouched:
`sndSingleBulletShot` is still `0x004BF5EA` first person and `0x004BF5EB` third. Only the third of
those is a bank that holds audio. `0x004BF5EA` is a **list event with one child** — its payload is
four bytes longer than a leaf's, and those four bytes are the child id `0x004BF5E9`, which is the
bank actually replaced. See [`.spk`](../../docs/docs/file-formats/spk.md#binary-event-objects).

The clip is encoded twice because the two slots want different channel counts: first person is
**stereo**, played flat on the player; third person is **mono**, because it is a 3D point emitter in
the world. Both are 44,100 Hz IMA-ADPCM, matching what they replace. The sibling descriptor's
byte-length fields were rewritten to the new stream length by hand — `jackall-cli spk import` swaps
the audio but leaves them describing the old clip.

The mesh was built inside the Dragunov's pack, so it inherited the Dragunov's material table. Its
body clusters are moved onto `DART_RIFLE_PASTIC` — a material nothing else uses, already in both
worlds' `depload`, and unreferenced once this mod replaces the mesh that was its only reader. The
material is **appended** to the mesh's list rather than swapped in place, because `SCOPE_HI` draws
144 triangles through the body's old material and has to keep doing so.

It is the Dart Rifle's plastic rather than its metal because it is the one that declares a cube map,
and the cube map is what makes steel read as metal. It carries the Dragunov's, `genericcubemap01`,
at 0.2 — half the Dragunov's 0.4, which read too reflective in game — gated by the control map's
red like the highlight, so the wood reflects nothing. The steel's albedo is cut to 35% where the red
is full, from 0.221 to 0.081 effective, so the reflection adds to a dark base rather than washing it
out. Everything else, rust layer included, is the material this used to ship on.

The wood is graded in the textures, picked out as what the control map leaves matte and the rust map
leaves black: about 18% darker and reddish-brown (red to green 1.35 → 1.73), with its control red
raised from 0.03 to 0.25 for a varnish highlight. The worn map keeps the old red, so that shine fades
as the gun wears.
`SpecularPower` is 150 rather than the Dragunov's 30, for a small, sharp highlight on wood and steel
alike — the two share the material, so one cannot be tightened without the other.

`weapons.Special.Dart_Rifle` is the Dragunov's entity archetype with the identity and the model path
changed — that carries the five-part list including `ACCESSORY02`, the Dragunov skeleton,
`sPartName`, `iAnimationValue` and `bUseHiResScope` across in one piece. The bounding boxes are then
regenerated from the shipped mesh.

It also carries [Aiming Overhaul](../aiming-overhaul/README.md)'s scope data, a `CFCSEDataComponent`
with the Dragunov's values: Aiming Overhaul's own `aiming-overhaul\reticles\pso.png` reticle, rim
0.36, lens centre (−0.00254, −0.02073) and a raise of 0.1819 m. The Dragunov's measurements are the
VSS's own: its `SCOPE_HI_LOD0` decodes to the Dragunov's positions vertex for vertex, on the same
`SCOPE_HI` node, moved by the same skeleton and aim clips, and its weapon properties keep the
Dragunov's iron-sight field of view. Without Aiming Overhaul the component does nothing, and without
FCSE the engine skips it. With Aiming Overhaul both mods set the Dart Rifle's scope keys, JackAll
reports each and keeps the later layer's, so the VSS has to come after Aiming Overhaul in the load
order.

`WeaponProperties.Special.Dart_Rifle` is the vanilla Dart Rifle with nineteen values changed:

| field | from | to |
| --- | --- | --- |
| `sDisplayName` | `Dart` | `VSS Vintorez` |
| `selFireRateMode` | 2 PrepareShot | 0 SingleShot |
| `iFireRate` | 120 | 85 |
| ammo string + `ammoAmmoType` | `darts` / `FC2096BC` | `sniperrifle` / `7D6BD5F2` |
| `iAmmoInClip` | 1 | 10 |
| `iMaxAmmo{Casual,Experimented,Hardcore,Infamous}` | 9/4/3/2 | 40/20/20/10 |
| `BulletCaseBone` + twin | `FX_CASING` / `D431B68E` | `FX_Casing` / `2365743E` |
| `fIronsightFOV` | 0.3 | 0.28 |
| `fUnjamTime` | 4.4 | 2.5 |
| `nForcedFailureMin/MaxCausal` | 0 / 0 | 2 / 2 |
| `nForcedFailureMin/MaxExperimented` | 0 / 0 | 1 / 1 |
| `nForcedFailureMaxHardcore` | 0 | 1 |

The last four give it the **Dragunov's** reliability rather than the Dart Rifle's, which never fails
at all. `fJamProbabilityPerReload` — in `ReliabilityLevelsData` on the *weapon* archetype, per reload
and zero at full condition — and `iClipsForSelfDestruct` = 20 needed no change: the two weapons
already carry identical values for both.

It keeps `bIsSilent = True`, `selCategory = 3` (Special slot), `sName`, and `archPickupArchetype`.

## Install

From this repo, straight off the layer:

```
jackall-cli mod build   --game "C:\Games\Far Cry 2" --layer mods\vss-vintorez\layer
jackall-cli mod restore --game "C:\Games\Far Cry 2"      # undo
```

Or from a packaged `.zip`, which is what a mod manager takes — `--layer` accepts either:

```
jackall-cli mod build --game "C:\Games\Far Cry 2" --layer vss-vintorez.zip
```

**Buy the weapon again after installing.** A weapon already in inventory keeps the archetype it was
acquired with, so a save that already holds a Dart Rifle shows the new model on the old behaviour.

### Packaging it for a mod manager

A JackAll layer archive is defined by two reserved folders **at the archive root** — `mods\` for game
content and `plugins\` for FCSE plugins. This mod uses only the first, so the package is the contents
of `layer\` (which already has `mods\` at its top) plus the readme:

```
vss-vintorez.zip
├── mods\…          ← the layer, verbatim
└── README.md       ← ignored by both installers; there for whoever opens the zip
```

JackAll and the [Vortex extension](../../tools/vortex-farcry2/) read the same shape, and Vortex stages
it as-is. `jackall-cli mod inspect <zip> --game …` is the check that it is a valid layer and that the
root was read correctly.

Two things worth knowing when you build the archive:

- **The zip filename becomes the mod's display name** in JackAll's list — there is no manifest to
  carry one.
- **Entry paths must use forward slashes.** .NET Framework's `ZipFile.CreateFromDirectory` (what
  PowerShell 5.1's `Compress-Archive` sits on) writes the platform separator, producing backslash
  entries that violate the zip spec and confuse other extractors. Python's `zipfile`, 7-Zip and
  `Compress-Archive` on PowerShell 7 all get it right.

## Building it

**Only the layer is checked in.** The build machinery that produced it — the transplant and bake
scripts, the donor pack, the source model, the reference renders — stays out of the repo: the
scripts are hardcoded to this weapon and this machine's paths, the donor pack is regenerable in one
command, and the source model is third-party.

What transfers is the method, and it is written up in full:

- [replacing an existing weapon](../../docs/docs/modding/replacing-a-weapon.md) — the archetype and
  the mesh, including which part each piece of geometry belongs on and why `SCOPE_HI` is a complete
  sight picture rather than an eyepiece.
- [texturing a replaced weapon](../../docs/docs/modding/texturing-a-weapon.md) — the PBR conversion,
  finding a material this weapon is allowed to own, and the specular settings that decide whether it
  reads matte or polished.

The one rule worth repeating here, because every scope defect in this build's history was a legal
file that passed every numeric gate: **render it and compare against the donor before installing.**
The donor works in game, so any difference between the two images in the same view is your bug.

## What is left

- **One material for the whole body.** The stock takes the same specular response as the steel,
  separated only by the control map's red rather than by a material of its own. Splitting it needs
  the transplant re-run, not new textures.
- **No normal map, and the `Weapon` shader cannot take one** — none of its six permutations samples
  `NormalTexture1`. The source's normal map can reach the game only through a `Generic` material,
  which gives up the worn look, or baked into the control map the way the AR-16's plastic patterns
  its highlight. See [texturing a replaced weapon](../../docs/docs/modding/texturing-a-weapon.md).
- **`pickups.Weapons.DartRifle_new.Multi.Dropped`** was skipped on the single-player rule, so a
  dropped VSS in multiplayer still has no barrel.

## Deliberate, not missing

- **Damage is light.** `Stim_ImpactDamage.nLevel` is 7, the MAC-10's, against the Dragunov's 25, and
  `fPhysImpulse` 10 against 60, so it kills a soft target but does little to a tough one — which is
  what makes it a stealth weapon rather than a battle rifle; a red barrel takes 10 hits. The level is
  also what the bullet pierces with: 7 goes through one body or thin cover with 1 left, and the
  `Kill` severities would make that hit kill too (inferred, not tried). It does **not** tranquilize: both
  hit-location severities are `Kill`, it fires `Bullet` rather than `Projectile`, and no dart is
  spawned. `MuzzleStims.fRadius` is 2.5 m against the Dragunov's 150, and that — not `bIsSilent` —
  is what carries the suppression.
- **The coarse LOD tiers cost more than the donor's.** LOD3 and LOD4 ship LOD2's budget, 1,428 and
  1,189 against 278 and 96, because this model is some forty disconnected shells and decimating below
  LOD2 turns them into slivers. Accepted; reaching the donor's numbers needs hand-authored tiers.
- **LOD0 is undecimated** at 20,390 triangles, about 1.6× the heaviest weapon Ubisoft shipped. The
  first-person viewmodel never leaves LOD0, so it is the one mesh whose detail is always on screen.

## Credit

This work is based on **"VSS «Винторез»"**
(https://sketchfab.com/3d-models/vss-b1ef04a89cd44300b082d952fea94957)
by **Zol4ik** (https://sketchfab.com/Zol4ik) licensed under
**CC-BY-4.0** (http://creativecommons.org/licenses/by/4.0/).
