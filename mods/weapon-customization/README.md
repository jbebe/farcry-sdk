# Weapon Customization

Attachments and fire modes for the player's guns in Far Cry 2, chosen on one key. Step 1 of the mod:
the key, the fire modes, the selector, the suppressor, the laser, sights and unfolded stocks.

## The key

A new control, **Weapon customization**, B by default, bound press and release in `common_weapons`, the
map that is live on foot with a gun in hand. The game's own B binding is in the healing map only.

- **Tap** (released within 250 ms): cycles the fire mode of the gun in hand and plays that gun's own
  `sndEmptyWeapon`. A gun with one mode does nothing.
- **Hold** (still down at 2 s): opens the accessory selector. It reads the keyboard's own 1, 2 and 3
  (`GetAsyncKeyState`, whatever the player bound to them, only while the game's window has the focus):
  1 fits or takes off the suppressor, 2 the laser, 3 steps to the next sight. While it is open every weapon slot's
  signal (`select_hand_to_hand_weapon`, `select_secondary_weapon`, `select_primary_weapon`,
  `select_special_weapon`) becomes a signal nothing listens to, so the stock select never runs. The key
  again, aiming, firing, sprinting, reloading, another gun asked for or the gun changing closes it, and
  the press that closes it is swallowed.
  Opening and closing, by any path, is sent to Aiming Overhaul as the message
  `WeaponCustomization.Selector`, one byte, 1 open and 0 closed; Aiming Overhaul raises and turns the gun
  for a look while it is open (Aiming Overhaul's Inspect pose).

## Fire modes

Fire mode is the burst length of the gun's fire strategy: 0 automatic, 1 a round a pull, 3 a burst of
three. `gun_types.cpp` holds the table of gun types; a variant of an archetype such as
`weapons.Primary.AK47.AK47_gold` is its base type.

## Setup

`setup.cpp` keeps one setup per gun type, shared by every gun of it and saved on the player's entity:
`WeaponCustomization.<archetype>.FireMode`, `.Suppressor`, `.Laser` and `.Sight` (the sight's place in the type's
list, one more, so that 0 is none chosen: the type's stock sight). The gun in hand's setup is cached
when the gun changes; the parts read the saved one for any gun the player carries.

## Properties copy

Every gun of an archetype shares one `CWeaponFireBulletProperties` (0x508 bytes), which its
`CWeaponFireBulletStrategy` reads through `strategy+0x50`, so a soldier's AK and the player's read the
same object. Each frame, for the gun in hand, `engine/properties.cpp` points that pointer at a copy
of the shared object holding the burst length of the gun's fire mode and, when suppressed, the
donor's sounds; the copy is made once per shared object, burst and donor and kept for the session.
A gun whose setup differs from its archetype in nothing is pointed back at the shared object. The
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
- **Flash**: `engine/muzzle.cpp` hooks `SpawnMuzzleFlash` and `GetNodeWorldMatrix`; while the player's
  suppressed gun spawns its flash, the muzzle bone's matrix is moved along its Y axis by the type's
  reach, so the flash sits at the end of the can.

## Sights

Key 3 in the selector steps the gun in hand through its type's sights, wraps round, applies the sight at
once and plays the fitting sound. A type with no sights, or one, takes no key 3.

| Gun | Sights, in order | Stock |
|---|---|---|
| Dragunov | irons, own PSO | own PSO |
| AR-16 (M16) | irons, holo, own carry-handle scope | own scope |
| AK-47 (+gold) | irons, holo, the Dragunov's PSO-1 on its side rail | irons |
| FN FAL, G3KA4, M249 | irons, holo, AR-16 scope | irons |
| MP5, SPAS-12, USAS-12, Ithaca 37 | irons, holo | irons |
| PKM | irons, holo on a rail on the feed cover (part bound to the cover's `CASING` bone) | irons |

Which gun takes what is what a mercenary could have had fitted in 2008: the AK's 4x scope is the Soviet
PSO-1 its side rail takes, no 4x scope goes on a 9 mm gun or the PKM, and the pistols take only a
laser, the 6P9 being the game's suppressed pistol (design log, `docs/docs/design/weapon-customization.md`).

`sights.cpp` sets what a sight asks of the player's gun in hand: when the gun changes and when the sight
does (`Apply`: the parts, Aiming Overhaul's keys, the message), and every frame (`Follow`: what the
engine can overwrite).

| Sight | Parts | Scope picture flag (weapon +0x85) | Field of view |
|---|---|---|---|
| own scope | `SCOPE_BODY` | on | the gun's own |
| irons | none | off | the AK-47's on the Dragunov, else the gun's own |
| holo | `HOLO` | off | the AK-47's on the Dragunov, else the gun's own |
| AR-16 scope | `SCOPE_AR16` | on | the M16's |
| PSO-1 (AK) | `SCOPE_PSO` | on | the Dragunov's |

- **Eye**: the gun instance's `CameraOffsetIronsight` (`*(weapon+0x24)+0x78`), which the camera reads
  every frame and nothing but a debug console command writes, is set to (0, 0, rise): the gun's
  `WeaponCustomization.IronsUp`, plus `HoloUp` for the holo. A key the data lacks is 0. Down a scope the
  plugin leaves it alone: Aiming Overhaul settles the eye behind the scope's lens itself.
- **Field of view**: `CWeapon::OnEquip` copies the gun's `fIronsightFOV` into the pawn's iron-sight
  transition (pawn data +0xF4) once, and the camera reads it every frame, so a change shows at once. A
  sight with a donor writes the donor's value there each frame, read from the weapon properties
  repository; going back to the gun's own writes its own back.
- **A borrowed scope's lens**: Aiming Overhaul draws the zoomed world in the scope's ocular, with the gun
  still drawn, so a host needs no sight picture of its own; the scope picture flag only tells the engine
  to zoom.
- **Aiming Overhaul's keys** on the weapon entity, all removed first, then set: irons `HoldBreath` 0;
  holo `HoldBreath` 0, `Holo` 1, `HoloWindow.*` copied from the gun's `WeaponCustomization.HoloWindow.*`,
  the reticle and `ScopeReticleLit` 1; a borrowed scope the reticle Aiming Overhaul's data gives its own
  gun (the M16's lit, the Dragunov's not) and `ScopeOcularX/Y/Z/Radius` copied from the gun's
  `WeaponCustomization.ScopeOcular*` (the lens on that host, model space, metres); own scope none. Irons
  also set `SightPitch` from the gun's `WeaponCustomization.IronsPitch` (degrees; the Dragunov's and
  AR-16's irons tilt), absent meaning 0. Then the message `WeaponCustomization.Changed` goes out, which Aiming Overhaul answers by
  reading the gun again.
- **A scope picture hides a sight's part**: while the engine itself shows and hides parts, a part to be
  drawn is left to it, so `SCOPE_BODY` is not in front of the Dragunov's picture.

## Laser

A gun type with a `LASER` part takes one: AK-47 (+gold), FN FAL, G3KA4, AR-16 (M16), MP5, Uzi, MAC-10,
M249, PKM, SPAS-12, USAS-12, Ithaca 37, and on the pistols, clamped to the trigger guard, the Desert
Eagle and the Star .45. Its model part `LASER` is a managed part, hidden everywhere and shown on the
player's guns when the type's setup has the laser on. Key 2 in the open selector fits or takes it off,
saves it, applies it at once and plays the fitting sound (`Suppressor::kToggleSound`).

While it is on, `sights.cpp` sets `AimingOverhaul.Laser` 1 and `AimingOverhaul.LaserX/Y/Z`, copied from
the gun's `WeaponCustomization.LaserX/Y/Z` (the emitter, model space, metres), on the gun's entity in the
same set-and-remove as the sights' keys, and sends `WeaponCustomization.Changed`. Off, the keys are
removed. Aiming Overhaul draws the dot and aims the shots along the barrel; the plugin draws nothing.

## Model parts

A gun's mesh is made of parts, each drawn or hidden on its own, and the mod knows each by its `_LOD0`
name (the mesh detail it draws), which no stock part shares. gun_types.cpp holds the one table of gun
types: each one's fire modes, sights and the parts it manages. A part is added (hidden by default) or cut
(shown by default); the SPAS-12 has `STOCK_FOLDED` and `STOCK_OPEN`, and on the player's guns the stock
is unfolded. `SCOPE_BODY` (the Dragunov's PSO and the AR-16's scope, shown by default), `HOLO`,
`SCOPE_AR16` and `SCOPE_PSO` (hidden by default) are shown on the player's guns by the sight; `SUPPRESSOR` by the
suppressor.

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
  customization.cpp          the key: tap, hold, the frame
  gun_types.cpp              the table of gun types: fire modes and managed parts
  setup.cpp                  the saved setup of each gun type: fire mode, suppressor, laser, sight
  sights.cpp                 what a sight and the laser set on the gun in hand: parts, eye, field of view, keys
  suppressor.cpp             the donor sounds of a suppressed gun
  parts.cpp                  which parts are drawn on which gun
  selector.cpp               the selector's state and the signals it takes
  engine\                    the game's own seams: the frame, the signal dispatcher, the player and
                             the gun in hand, the sound system, a gun's properties copy, the muzzle
                             flash, a gun's model parts, the scope flag, eye and field of view
layer\mods\
  config\                    the control and its bindings
  languages\                 the control's label, in every language
layer\plugins\weapon-customization\   the built plugin, staged here by build.ps1
```

## Building

```
.\build.ps1                                  # x86 release -> layer\plugins\weapon-customization\WeaponCustomization.dll
.\build.ps1 -Install "C:\Games\Far Cry 2\bin"   # and build the layer into the game
```