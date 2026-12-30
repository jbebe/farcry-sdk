# Weapon Customization

Attachments and fire modes for the player's guns in Far Cry 2. Step 1 of the mod: the fire modes, the
selector, the suppressor, the laser, sights and unfolded stocks.

## The keys

The mod rides the stock reload control and has one of its own, Fire mode.

- **Reload held** (still down at 0.4 s) on a gun that has something to change (an accessory bought for
  it, or two sights free or bought, The shop) with the sights down opens the accessory selector. The mod
  hooks the reload action, the `reload` signal the game raises for whatever key or button is bound to it,
  not the R key. On such a gun the `reload` press is swallowed, and `stop_reload_weapon_customization`,
  bound on release beside reload in `common_weapons` (the map live on foot with a gun in hand) and
  `common_passenger`, becomes `reload` when it comes before 0.4 s: a tap reloads as the control is let go.
  A rebind renames the key in both bindings of those maps alike, so the release follows it. A jammed
  gun, a gun with nothing to change and a gun aimed down the sights get the press as stock; the reload
  clears a jam. The reload action again, with the selector open, closes it and reloads.
- **Fire mode** is a control of the mod's own, in Options > Controls under Weapons, middle mouse
  (`mouse:mb`) by default and rebindable; the controller has no free button, so it has no binding. Its
  signal, `cycle_fire_mode`, is bound in `common_weapons` and cycles the gun's fire mode and plays that
  gun's own `sndEmptyWeapon`. The layer adds the control to `defaultusercontrols.xml` (the
  `CATEGORY_WEAPONS` fragment), its remap map `common_fire_mode_remap` imported into `common_weapons`, and its menu
  label, an `Actions` string `fire_mode` in every language the game has.
- The selector reads the keyboard's own 1, 2 and 3 (`GetAsyncKeyState`, whatever the player bound to
  them, only while the game's window has the focus): 1 fits or takes off the suppressor, 2 the laser, 3
  steps to the next sight. A scripted run presses one without the keyboard by sending `key 1` to
  `key 3` on the FCSE channel `weaponcustomization` (DevTools' remote `send`). While it is open every weapon slot's signal (`select_hand_to_hand_weapon`,
  `select_secondary_weapon`, `select_primary_weapon`, `select_special_weapon`) becomes a signal nothing
  listens to, so the stock select never runs. Aiming, firing, sprinting, another gun asked for
  or the gun changing closes it, and the press that closes it is swallowed; reloading, healing, a grenade, or leaving or changing a passenger seat closes it and goes ahead.
- While it is open the game's floating tutorial hint, top centre, names the keys the gun offers: one of
  seven `Tutorial` strings, `WC_KEYS_` and the key digits (`123`, `12`, `13`, `23`, `1`, `2`, `3`), shown and hidden through the game's Lua
  (`CGameMessageBoxHelper`) from the frame. An id missing from a language shows an empty band.
- Opening and closing, by any path, is sent to Aiming Overhaul as the message
  `AimingOverhaul.Inspect`, one byte, 1 open and 0 closed; Aiming Overhaul raises and turns the gun
  for a look while it is open (Aiming Overhaul's Inspect pose).

## Fire modes

Fire mode is the burst length of the gun's fire strategy: 0 automatic, 1 a round a pull, 3 a burst of
three. `gun_types.cpp` holds the table of gun types; a variant of an archetype such as
`weapons.Primary.AK47.AK47_gold` is its base type.

The weapon panel's bullet icon shows the gun in hand's mode, on every gun: four bullets for full auto,
three for a burst, one for a round a pull (`hud.cpp`). The layer adds two images to the HUD package's
`a_ammo_bullet_fade`, the stock icon cropped to its left three bullets and its left one
(`models/hud_layer.py`, fragments of the ten `hud.mgb`), and exports them with the stock icon as
`WC_FIREMODE_THREE`, `WC_FIREMODE_ONE` and `WC_FIREMODE_FOUR`; the plugin shows one and hides the
others. A gun the mod gives modes to shows its mode's burst; any other, the engine's own fire rate
mode. A fire mode switch sets the HUD's tried-reload byte, so the panel comes up as it
does for a reload.

## Setup

`setup.cpp` keeps the setup of each gun the player carries on the gun's own entity, so two guns of one
type differ and the save carries it: `WeaponCustomization.FireMode`, `.Suppressor`, `.Laser`, `.Sight` (the
sight's place in the type's list, one more, so that 0 is none chosen: the base sight) and `.Bare`. A gun with
no keys has its first fire mode, no suppressor, no laser and its base sight. The gun in hand's setup is read
when the gun changes and written by the selector's keys and the fire mode switch; `parts.cpp` gives each
carried gun's slot a copy of what that gun shows, read on the game thread when the gun is first carried,
when its setup changes and when what is bought does, so no draw reads entity data.

The base sight is the type's stock sight for a gun as the game has it (a soldier's, one found or a mission's:
the AR-16's, Dragunov's and M1903's own scope, irons for the rest) and irons for a bare gun, one bought from
the armory, which carries `.Bare`. The plugin tells the armory by hooking `CPickupWeapon::Pick`
(`engine/pickup.cpp`, `FCSE::Uplay(0x00099E90)`, `RET 8`): the weapon pickups of the armory's wall alone have
a respawn time above 0 (the float at pickup + 0x1C, which the engine itself tests to send its purchase event),
and every gun the player's inventory has after such a pick that it lacked before is marked bare. Nothing is
written for a gun from anywhere else.

A gun the player drops keeps its setup. The plugin hooks `CInventoryViewPawn::DropWeapon` (`engine/pickup.cpp`,
`FCSE::Uplay(0x0012DB20)`, `RET 8`, the inventory, the gun and a flag), which makes the weapon pickup and returns its
`CPickupWeapon`: when the inventory is the player's, the gun's saved keys are read before the call and written onto the
pickup's entity after it. The engine makes a new `CWeapon` when the pickup is picked, so the same `Pick` hook reads the
keys off the pickup of a pick by the player that is not the armory's and writes them onto each gun that entered the
inventory. A pickup with no keys, a soldier's or one found, gives a gun as the game has it.

What a gun wears is the saved choice and what is bought: a suppressor, laser, holo or borrowed scope
whose shop item is not bought counts as off (a sight falls back to the base one), and the saved choice
comes back once it is. A key steps only through what is bought or free: a gun's own scope is free on a
gun that came with it and needs its bloc's scope on a bare one.

## The shop

The accessories are eight items of the arms dealer, `layer\mods\engine\gamemodes\gamemodesconfig.xml\WeaponBazaar.xml`,
appended after the stock Equipment Items (`category="equipment"`, `subcategory="accessory"`, no bonus
plan, no picture, no dependency, no "new items" notice), with their names in each language's
`WeaponBazaar` strings, each a kit (the NATO Suppressor Kit), as one purchase fits every gun of its
side. Each type is Soviet (AK-47, PKM, Dragunov) or NATO (every other), and each accessory is sold
once per side, the NATO kit dearer as it fits more guns:

| Item `name` | Cost, NATO / Soviet | On sale | Fits |
|---|---|---|---|
| `nato suppressor`, `soviet suppressor` | 60 / 45 | act 2 | the type's `SUPPRESSOR` |
| `nato holo sight`, `soviet holo sight` | 35 / 20 | act 1 | the holo |
| `nato laser`, `soviet laser` | 20 / 12 | act 1 | the type's `LASER` |
| `nato scope mount` | 40 | act 1 | the own scope of a bare AR-16 and M1903, the AR-16's scope on the FN FAL, G3KA4 and M249 |
| `soviet scope mount` | 12 | act 1 | the own PSO of a bare Dragunov |

The game records an item's `name` in the player's `CEconomyComponent` when it is bought, and the save
carries it. The plugin reads that list on the game thread when the gun changes, after a load and as the
selector opens (`dunia/economy.h`, shared with Inventory Overhaul). Fire modes, the irons, the own scope of a gun that came
with it and the SPAS-12's stock need nothing bought. DevTools' `buy <name>` records an item without the
shop, for tests.

## Sights window

Developer-only: with DevTools installed, its overlay has a "Weapon Customization" window that moves the
eye, tilt and turn of the gun in hand's irons or holo live (sliders for eye right and up in mm, and tilt and
turn left and right in degrees, Reset, and the values as the data keys hold them to copy). Changes live in memory only.

## Properties copy

Every gun of an archetype shares one `CWeaponFireBulletProperties` (0x508 bytes), which its
`CWeaponFireBulletStrategy` reads through `strategy+0x50`, so a soldier's AK and the player's read the
same object. Each frame, for the gun in hand, `engine/properties.cpp` points that pointer at a copy
of the shared object holding the burst length of the gun's fire mode and, when suppressed, the
donor's sounds and muzzle stims; the copy is made once per shared object, burst and donor and kept
for the session. A gun whose setup differs from its archetype in nothing is pointed back at the shared object. The
strategy is made again whenever its gun is, which the per-frame check puts right.

## Suppressor

A gun type with a `SUPPRESSOR` part takes one: AK-47, FN FAL, G3KA4, M16, Uzi, MAC-10 and the M1903.
The rifles' can is the DLC silenced shotgun's, painted black; the Uzi's and the MAC-10's is Far Cry 3's tube.
Its model part `SUPPRESSOR` is a managed part, hidden everywhere and shown on the player's guns when the
type's setup has the suppressor on. Key 1 in the open selector fits or takes it off, saves it, sets the
parts at once and plays the weapon pickup grab (`Suppressor::kToggleSound`, one constant).

- **Sound**: through the properties copy, from whatever data is installed. Automatic guns take the
  fire sounds of `weapons.Primary.MP5`, the M1903 those of `weapons.Secondary.SilencedMakarov_6P9`:
  the donor's shared `CWeaponFireBulletProperties` is fetched through the weapons repository
  (`LoadWeaponProperties`, which loads it on the first request) and its sound block, 0x454-0x4A0
  but for the empty click, is copied whole: single shot, start, stop, echoes, types, fade-out,
  distance multilayer, first and third person. Retail data gives the MP5's loop; with Sound Overhaul
  it gives its per-round single shot, which its hook plays. The banks of every id copied are held
  (`Sound::Hold`) when the copy is made. A donor the game does not have is logged once and the gun
  keeps its own sounds.
- **Hearing**: the copy also takes the donor's `MuzzleStims` array and count (`+0x1A4`, `+0x1A8`), the
  Bang soldiers hear a shot by, so they hear a suppressed gun as near as the donor: 5 m (MP5), 2.5 m
  (6P9). The stims are the donor's own objects, kept by the repository; the impact, victim and weapon
  stims stay the gun's.
- **Flash**: `engine/muzzle.cpp` hooks `SpawnMuzzleFlash` and the muzzle light request that follows it;
  the player's gun with its suppressor on spawns no flash particle and no light, as a real suppressor
  hides them. Every other gun flashes as stock.

## Sights

Key 3 in the selector steps the gun in hand through its type's sights, wraps round, applies the sight at
once and plays the fitting sound. A type with no sights, or one, takes no key 3.

| Gun | Sights, in order | Stock (bare: irons) |
|---|---|---|
| Dragunov | irons, own PSO | own PSO |
| M1903 | irons (the Springfield's peep leaf and blade), own scope | own scope |
| AR-16 (M16) | irons, holo, own carry-handle scope | own scope |
| AK-47 (+gold) | irons, holo | irons |
| FN FAL, G3KA4, M249 | irons, holo, AR-16 scope | irons |
| MP5, SPAS-12, Ithaca 37 | irons, holo | irons |
| PKM | irons only: it takes the laser but no holo (the user 2026-12-20) | irons |

Which gun takes what is what a mercenary could have had fitted in 2008: the AK takes no scope (the user
2026-12-18), no 4x scope goes on a 9 mm gun or the PKM, and the pistols take only a
laser, the 6P9 being the game's suppressed pistol (design log, `docs/docs/design/weapon-customization.md`).

`sights.cpp` sets what a sight asks of the player's gun in hand: when the gun changes and when the sight
does (`Apply`: the parts, Aiming Overhaul's keys, the message), and every frame (`Follow`: what the
engine can overwrite).

| Sight | Parts | Scope picture flag (weapon +0x85) | Field of view |
|---|---|---|---|
| own scope | `SCOPE_BODY` | on | the gun's own |
| irons | none; on the AR-16 `REAR_SIGHT` | off | the AK-47's on the Dragunov, else the gun's own |
| holo | `HOLO`; on the AR-16 `HOLO` and `REAR_SIGHT` | off | the AK-47's on the Dragunov, else the gun's own |
| AR-16 scope | `SCOPE_AR16` | on | the M16's |

- **Eye**: the gun instance's `CameraOffsetIronsight` (`*(weapon+0x24)+0x78`), which the camera reads
  every frame and nothing but a debug console command writes, is set to (right, 0, rise): the gun's
  `WeaponCustomization.IronsUp`, plus `HoloUp` for the holo, and down the irons `IronsRight` (the M1903's
  eye stands 2.5 mm left of its sight line). A key the data lacks is 0. Down a scope the
  plugin leaves it alone: Aiming Overhaul settles the eye behind the scope's lens itself.
- **Field of view**: `CWeapon::OnEquip` copies the gun's `fIronsightFOV` into the pawn's iron-sight
  transition (pawn data +0xF4) once, and the camera reads it every frame, so a change shows at once. A
  sight with a donor writes the donor's value there each frame, read from the weapon properties
  repository; going back to the gun's own writes its own back.
- **Raise time**: the same `OnEquip` copies `fIronsightTransitionTime` into the pawn's transition (pawn data
  +0xE8), which the easing reads every frame. The irons of a gun whose own sight is a scope's (the
  Dragunov 0.4 s, the M1903 0.35 s, the AR-16 0.3 s) take the raise time of an iron-sight rifle, written each
  frame from the weapon properties repository: the Dragunov's from the AK-47 (0.2 s), the M1903's and the
  AR-16's from the FN FAL (0.2 s); its scope takes the gun's own back. The curve stays the gun's own.
- **A borrowed scope's lens**: Aiming Overhaul draws the zoomed world in the scope's ocular, with the gun
  still drawn, so a host needs no sight picture of its own; the scope picture flag only tells the engine
  to zoom.
- **Aiming Overhaul's keys** on the weapon entity, all removed first, then set: irons `HoldBreath` 0;
  holo `HoldBreath` 0, `Holo` 1, `HoloWindow.*` copied from the gun's `WeaponCustomization.HoloWindow.*`,
  the reticle (`aiming-overhaul\reticles\red-dot.png` on a NATO type, this mod's
  `weapon-customization\reticles\green-dot.png` on a Soviet one) and `ScopeReticleLit` 1; a borrowed scope the reticle Aiming Overhaul's data gives its own
  gun (the M16's, lit) and `ScopeOcularX/Y/Z/Radius` copied from the gun's
  `WeaponCustomization.ScopeOcular*` (the lens on that host, model space, metres) and, for the AR-16's
  scope, `ScopeFree` 1 (the scope keeps the host gun's own movement) and `ScopeBorrowed` 1 (the host has no
  sight picture for it, so it shows in its lens whatever Aiming Overhaul's setting); own scope none. Irons
  also set `SightPitch` from the gun's `WeaponCustomization.IronsPitch` (degrees; the Dragunov's and
  AR-16's irons tilt), absent meaning 0, and `SightYaw` from `WeaponCustomization.IronsYaw` (degrees the iron
  line points right of the view axis, which the shots follow), absent meaning 0. Then the message `AimingOverhaul.GunChanged` goes out, which Aiming Overhaul answers by
  reading the gun again.
- **A scope picture hides a sight's part**: while the engine itself shows and hides parts, a part to be
  drawn is left to it, so `SCOPE_BODY` is not in front of the Dragunov's picture.

- **Sights that cannot be drawn** are not offered: while Aiming Overhaul's message
  `AimingOverhaul.SightsDrawn` says 0, as on Direct3D 10, the holo and the AR-16's scope on another gun count
  as not bought, and the saved choice comes back once it says 1.

## Laser

A gun type with a `LASER` part takes one: AK-47 (+gold), FN FAL, G3KA4, AR-16 (M16), MP5, Uzi, MAC-10,
M249, PKM, SPAS-12, USAS-12, Ithaca 37, and on the pistols, clamped to the trigger guard, the Desert
Eagle and the Star .45. Its model part `LASER` is a managed part, hidden everywhere and shown on the
player's guns when the type's setup has the laser on. Key 2 in the open selector fits or takes it off,
saves it, applies it at once and plays the fitting sound (`Suppressor::kToggleSound`).

While it is on, `sights.cpp` sets `AimingOverhaul.Laser` 1 and `AimingOverhaul.LaserX/Y/Z`, copied from
the gun's `WeaponCustomization.LaserX/Y/Z` (the emitter, model space, metres), and on a Soviet type
`AimingOverhaul.LaserGreen` 1 (a green dot, light and beam), on the gun's entity in the
same set-and-remove as the sights' keys, and sends `AimingOverhaul.GunChanged`. Off, the keys are
removed. Aiming Overhaul draws the dot and aims the shots along the barrel; the plugin draws nothing.

## Model parts

A gun's mesh is made of parts, each drawn or hidden on its own, and the mod knows each by its `_LOD0`
name (its entry's `hidNodeNameLOD0`), which no stock part shares. gun_types.cpp holds the one table of gun
types: each one's fire modes, sights and the parts it manages. A part is added (hidden by default) or cut
(shown by default); the SPAS-12 has `STOCK_FOLDED` and `STOCK_OPEN` (in every LOD tier, each tier's own stock
islands cut from its `FRAME_LOD<n>` and posed as LOD0's), and on the player's guns the stock
is unfolded. `SCOPE_BODY` (the Dragunov's PSO and the AR-16's scope, shown by default), `HOLO`,
`SCOPE_AR16` (hidden by default) are shown on the player's guns by the sight; `SUPPRESSOR` by the
suppressor. `REAR_SIGHT` (hidden by default, the AR-16 only) is the M16A2's rear sight, shown on the player's
gun under the irons and the holo and hidden under its own scope, so a soldier's AR-16 and a pickup keep the
scope. It is a 9 mm flip leaf, an upside-down U round its 5 mm aperture, between two guard ears on the carry handle's top, and the
windage drum on the right ear; the AR-16's irons line runs from the aperture's centre to the front post.
The M1903 is the scoped M1903A4, so its `SCOPE_BODY` is cut out and the original Springfield's irons are its own
parts, named the same: `REAR_SIGHT`, a flip leaf with a 3 mm peep aperture on the receiver (the user's 2.1 mm hole, scaled 1.5 times at build time), and `FRONT_SIGHT`, a ring over the
muzzle with a blade; both are modelled by hand and read from `tmp\derived\weapon-parts\m1903_irons.json`. A soldier's M1903 is
scoped and the armory's is on its irons; its scope is on key 3, and a bare one needs the NATO scope for it.

The five guns whose own mesh is cut or edited (SPAS-12, AR-16, Dragunov, M1903, and the AK-47 with the user's
lowered sight tops, read from `tmp\derived\weapon-parts\ak47_frame.json`; the gold AK-47 keeps the stock frame) are
shipped as models written over the game's own `.xbg` at its stock path, so one model per gun is ever loaded. The
player's guns' archetypes (`weapons.*`, not `_Merc` or `.AI`) list every added part; every other archetype that draws
the model lists only the stock parts cut out of FRAME (the folded stock, the scope), so a soldier's, dropped, shop or
pickup gun shows the stock gun apart from the user's mesh edits (the AK-47's lower sight tops, the Dragunov's raised
leaf). The other guns' parts are `<gun>_parts.xbg`
files drawn by the same archetypes alongside the untouched stock model: each part is full in LOD0 and one
degenerate triangle in the further tiers, as the engine draws a part from a second file only when every tier
lists it, and the parts are for the first-person view only.

The plugin hooks the engine's three places that set a part: `CGraphicComponent::SetObjectVisible`,
which every runtime show and hide goes through, so a scope exit's show-all cannot undo it;
`FinalizeLoad`, which sets every part of an entity to its default once its parts are made; and
`SetVisibilityNodes`, the save load's restore, which bypasses the first. A part's default goes by
its name alone, which no stock part shares, so a soldier's gun and a pickup need no matching. A part
not in the table is never touched. The player's guns are every weapon in their inventory, walked
once a frame, so a slung gun is set too.

## Layout

```
src\                         the FCSE plugin
  customization.cpp          the keys: reload held, fire mode, the frame
  gun_types.cpp              the table of gun types: fire modes and managed parts
  setup.cpp                  the saved setup of each gun: fire mode, suppressor, laser, sight, bare
  sights.cpp                 what a sight and the laser set on the gun in hand: parts, eye, field of view, keys
  suppressor.cpp             the donor sounds of a suppressed gun
  parts.cpp                  which parts are drawn on which gun
  selector.cpp               the selector's state and the signals it takes
  engine\                    the game's own seams: the frame, the signal dispatcher, the player and
                             the gun in hand, the sound system, a gun's properties copy, the muzzle
                             flash, the weapon pickup and drop, a gun's model parts, the scope flag, eye and field of view
layer\mods\
  config\                    reload's release binding, the fire mode control and its binding
  engine\gamemodes\          the shop's eight accessory items
  languages\                 the selector's hints, the items' names and the fire mode control's label, in every language
layer\plugins\weapon-customization\   the built plugin, staged here by build.ps1, and the green holo dot
```

## Building

```
.\build.ps1                                  # x86 release -> layer\plugins\weapon-customization\WeaponCustomization.dll
.\build.ps1 -Install "C:\Games\Far Cry 2\bin"   # and build the layer into the game
```