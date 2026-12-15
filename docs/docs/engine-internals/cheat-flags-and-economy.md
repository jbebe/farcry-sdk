# Cheat flags, vitals and the economy

What the `cheat_*` console commands actually reach, and what they do not. RE-verified against Steam
and GOG 1.03; implemented in `mods/DevTools/src/options/`.

## The game profile's cheat flags

Three `int32` fields on the game profile, and the whole of what the `-GameProfile_*` launch arguments
and the matching `cheat_*` console commands set:

| Offset | Flag | Console command |
|---|---|---|
| `+0x94` | GodMode | `cheat_GodMode` |
| `+0x98` | UnlimitedAmmo | `cheat_UnlimitedAmmo` |
| `+0xA0` | AllWeaponsUnlock | `cheat_AllWeaponsUnlock` |

Consumers compare them unsigned, so anything other than 1 and 0 risks reading as set.

**Setting one once is not enough.** A profile reload writes the file's values back over them, and a
multiplayer spectator transition clears GodMode outright, so anything that wants a flag held has to
re-apply it. The profile pointer itself is readable out of the `MOV EAX, [imm32]` that opens
`CWeaponBazaar::IsWeaponUnlocked`.

## What GodMode does not cover

Two things, and both are why the console command alone reads as unreliable in play.

### The health-failure threshold

GodMode suppresses damage but never *restores* health, so a player already below the failure
threshold when it is switched on stays one scratch from going down. The campaign player's vitals live
on `CFCXCountersComponentPlayerSP`:

| Offset | Field |
|---|---|
| `+0x44` | the `CCounter` health lives on |
| `+0x6C` | health-failure threshold |
| `+0x88` | forced failure |
| `+0xE8` | rescue state |
| `+0x140` | revive invulnerability |

The threshold is `80.0` from the constructor but **raised at runtime**, so it has to be read every
time rather than assumed.

Health sits at `+0x10` on the counter, and the way to raise it is vtable slot `+0x20`,
`CCounter::SetToMax` — a direct write to `+0x10` skips the HUD and event chain that hangs off it.

The last three rows are the states where the engine parks the player below the threshold *on
purpose*: a scripted forced failure, a buddy rescue, and revive invulnerability. Anything topping
health up has to skip all three, or scripted failures and rescues stop resolving.

### Vehicles

GodMode reaches no vehicle damage path at all. Two entry points on `CVehiclePhysComponent` carry it:

| Function | Uplay RVA |
|---|---|
| `ApplyHealthDamage` | `0x00067170` |
| `ApplyStimToParts` | `0x00071450` |

Both have gate bytes that would suppress damage — but those bytes are **recomputed every physics
step**, so clearing them does not hold and this is one of the few places a patch is the wrong tool.
Passing `0.0f` damage through `ApplyHealthDamage` is better than skipping the call, because the health
ratio at `+0x90` is still recomputed. `ApplyStimToParts` is safe to skip outright: both callers ignore
its return, and the collision-immunity timer it sets only throttles damage already suppressed.

The pawn keeps **no pointer to the vehicle it is in**, so the link has to be walked each frame:
`CVehicle::GetCurrentVehicle` (Uplay `0x000E7330`) from the seat fact, its ref block at `+0x08`, the
entity at `+0x0C`, then the physics component. The entity's async job must be flushed first (Uplay
`0x004DD4F0`), which means main thread only.

`GetVehiclePhysics` (Uplay `0x000649F0`) shares its bytes with 69 other component getters, and telling them apart by pattern needs the call displacement left unwildcarded — which
differs between builds. The address library knows the entry, so this is one case where the table is
strictly better than a pattern.

Drowning and scripted destruction are separate paths again, and stay lethal.

## IgnorePlayer and invincibility

The profile's property block (`RegisterProperties`, Steam `0x00049AD0`) registers `IgnorePlayer`
(`ai_IgnorePlayer` in the config's own name) at **`+0xD0`**, beside GodMode at `+0x94`, on the same
object the other flags use **(RE-verified, Steam)**. On `FarCry2_server` the object is `CGameConfig`, with
`ai_IgnorePlayer` at `+0xC0` and GodMode at `+0x84`. It is an `int32`, 1 to set and 0 to clear.

What reads it, on the server build **(RE-verified, server)**:

- `CSensorySystem::AddPawnsToKB` (`0x087045F0`) leaves the player out of an agent's visual knowledge
  base, so no merc newly sees him.
- `CSensoryStimProcessor::ProcessStim` (`0x08737D10`) drops stimuli from the player's actions.

A merc already fighting keeps its target, and animals use their own scanner, so the flag does not
quiet them **(inferred)**. The Steam read sites are not checked.

Damage itself is refused in `CFCXCountersComponent::CanDoDamage` (`0x087E7250` server) while
`IsInvincible` (`0x087F6CE0`) holds, which GodMode or a `SetInvincible` event sets **(RE-verified,
server)**.

## Unlimited ammo also makes healing free

Magazines and consumables come out of **one shared item decrementer** (Uplay `0x00145100`), which
returns early without decrementing anything while UnlimitedAmmo is set. So `cheat_UnlimitedAmmo`
silently makes syringes free too, and with them the malaria and health economy the campaign is built
around.

Nothing in the arguments distinguishes a syringe from a magazine — the only discriminator is **which
call site called**. Three sites spend a syringe, and all three end on the same thirteen bytes:

```
3B C1 75 04 33 C9 EB 02 8B 08 6A 01 E8
```

They are told apart by the instructions *ahead* of that tail, which differ in the stack slots they
read:

| | Prefix | Return address |
|---|---|---|
| A | `8B 44 24 18 8B 50 04 8B 00 8D 0C 90 8B 44 24 10` | match `+0x21` |
| B | `8B 44 24 1C 8B 50 04 8B 00 8D 0C 90 8B 44 24 14` | match `+0x21` |
| C | `8B 48 04 8B 10 8B 44 24 10 8D 0C 8A` | match `+0x1D` |

Each pattern ends on the `E8` opcode, so the return address is the match length plus four. All three
are unique across both shipped builds.

## The two act gates

`AllWeaponsUnlock` bypasses the per-weapon unlock list and nothing else, which is why the bazaar still
only stocks the current act. Two act-tag comparisons in `CWeaponBazaar::IsWeaponUnlocked` are the
rest:

```
80 7E 58 01   cmp byte ptr [esi+58h], 1     ; act tag, at pattern +3
75 09         jnz short +9
...
80 7E 58 02   cmp byte ptr [esi+58h], 2     ; at pattern +18
```

The tag is only ever 0, 1 or 2, so writing `0xFF` over each immediate makes both jumps unconditional.
One byte per site, branch displacements untouched.

## The economy

`CEconomyComponent` holds the wallet at `+0x10`. Three `int32` properties carry a diamond count into a
save, and they are distinguished by CRC-32 of the property name **and** field offset, because the two
HUD mirrors carry the same hash on a different object:

| Property | CRC-32 | Offset |
|---|---|---|
| `DiamondCount` (wallet) | `0x333DBF78` | `0x10` |
| `DiamondCount` (HUD) | `0x333DBF78` | `0x2BC` |
| `LastDiamondCount` (HUD) | `0x3A8909F7` | `0x2C8` |

A property descriptor is `+0x04` name, `+0x08` name hash, `+0x0C` field offset, `+0x10` flags.
`CConstIntProperty::Serialise` is shared by every `int32` property, so anything hooking it has to
filter on the descriptor. It is **not** an entry the address library knows, and neither is the game's
signal dispatcher — both stay on patterns.

Locating the component takes four sightings, because no single one covers every session: its
constructor, `AddDiamonds`, `RemoveDiamonds`, and the bazaar page snapshotting the wallet as it
opens. `RemoveDiamonds` is worth hooking before its own clamp and store, and anything mirroring its
arithmetic has to clamp to the balance the same way it does.

The component dies with the player while an external clock keeps running, so **every** write to a
sighted component needs a liveness test: a live local player, and the object still carrying the vtable
it was first seen with.

### What the player has bought

:::info[Verified via reverse engineering and in game]
Traced in the Steam `Dunia.dll`; the shop's lists were read out of a running game, retail GOG v1.03.
Addresses are Steam.
:::

The wallet also keeps the name of everything bought from the arms dealer: engine `std::string`s
(`0x1C` bytes each) at `+0x14`, and their count at `+0x18`.
`CEconomyComponent::AlreadyBoughtItem` (`0x1066ba10`) is a search of that list, so an upgrade is
bought when its name is in it.

The names are the shop's own. The shop, `CWeaponBazaar`, is a game mode service:
`0x104dbb80` (`__thiscall` on the `CGameModeManager` at `[0x11644d74]`, with its class id at
`0x11649fd8`, built by `0x1066b490` while the name at `0x11649fc8` is unset). It keeps three lists at
`+0x84`, `+0x90` and `+0x9c`, each a pointer and a count. Their records are `0xDC` bytes, with the name
as a `std::string` at `+0x04`:

| List | Items |
|---|---|
| 0 | 28 guns, `<gun> crate`: `ak47 crate`, `de crate` (the Eagle .50), `dart rifle crate`, … |
| 1 | 62 manuals, `<gun> operation manual` (accuracy) and `<gun> repair manual` (reliability) |
| 2 | 15: the bandoliers (`pistol belt`, `light assault webbing`, `shotgun bandolier`, `assault webbing`, `marksmans bandolier`, `rocketeer satchel`, `grenadier webbing`, `pyrotechnic satchel`, `gunner pack`), `camo suit`, `medium first aid manual`, `large first aid manual`, and the three weapon crates |

The pause menu's Upgrades page (`CFCXPausePlayerStatsPage::InitItem`, `0x1085b210`) reaches the same
records from a gun through its attribute list.

### The shop's items

:::info[Verified via reverse engineering]
The loader and the category match traced in the Steam `Dunia.dll`; the purchase, the icons and the
gates in the symbolized server build, whose shop is the same code with another record layout.
:::

The shop reads `<WeaponBazaar>` in `gamemodesconfig.xml` with `0x107381a0`:

- **Only `category` is matched** (`0x10736b60`): `weapons`, `manual` and `equipment` fill lists 0, 1
  and 2, the shop's three tabs, and an Item of any other category is dropped without a word.
  `subcategory` is kept and never compared, and a tab lists its items flat, in file order.
- **A purchase** takes the diamonds and records the Item's `name` in the bought list. Then:
  - a `bonus` adds that plan, and a bonus naming no plan, or none, adds nothing;
  - a `layer` enables that mission layer, if it exists;
  - an `unlockUpgrade` of 1 raises the HUD's "new items available" notice, which is all it does.

  An item already bought cannot be bought again.
- **`availability`** 1 waits for mission `A1GM00` and 2 for `A2SM06`; 0 is always.
- **`needsUnlock`** 1 holds an item back until Lua's `CWeaponBazaar:UnlockItem` (`0x107380f0`) puts its
  name in the wallet's unlocked list, as the convoy missions do.
- **A `dependencyItem`** must be bought first, and the row shows the lock until it is.
- **`cost`** is read into a byte, 1 to 255.
- **`icon`** is looked up only in `ui/hud.mgb`, whose icons are all `hud_icon_*`; no match draws no
  picture. The manuals and every Equipment row name `i_*` icons that exist nowhere, so they show none.
- **The pause menu's Upgrades page** walks the `<Summary>` lists, not the Items, so an Item with no
  Summary entry never shows there.

## The belt

How much of each belt item the player carries, as the HUD and Lua read it:

| Item | Where |
|---|---|
| Syrettes | `CInventoryViewPawn::GetAmmo` (`0x10126000`) for the ammo type `syringe`; the HUD caps it at 8 |
| Malaria pills | `CFCXCountersComponentPlayerSP+0xF0`, `RemainingPills`, a component of the player's entity (class id at `0x11649838`); Lua's `GetMalariaPillCount` (`0x109f8770`) caps it at 4 |
| Grenades, molotovs | gadgets: `CInventoryViewPawn::GetGadgetFromCategory` (`0x10129df0`, `__thiscall(view, const CStringID*)`) with `grenade` or `molotov`, then `CGadget::GetUses` (`0x101496c0`, `gadget+0x24`, then `+0x7C`) |

A gadget's category index sits at `gadget+0x24`, then `+0x54` in the PC build, where the server build
keeps its uses; the two lay that object out differently.

## Handing the player a gun

`cheat_add_playerweapon` (`0x10769760`) takes a full archetype name, calls `AddWeaponByName` and then
refills every gun. It neither makes room in the gun's class nor draws the gun. A pickup does both, in
`CPickupWeapon::SwitchWeapon` (server `0x090edce0`), which is the order to copy **(RE-verified)**:

| Step | Call | What it does |
|---|---|---|
| Find the class's gun | `GetWeaponFromCategory` (`0x10128fb0`) | The first carried gun of the class |
| Make room | `DropWeapon` (`0x1012db20`) | Does nothing while the player is on a mounted gun; leaves no pickup at reliability 0 or below |
| Add | `AddWeaponByName` (`0x1012b540`) | False if the archetype is unknown, or a gun with its item id is already carried |
| Wear | `SetReliability`, weapon vtable `+0xBC` | Capped at `MaxReliability` (`0x1012ea00`); at 0 or below, a gun that is not breakable goes back to 1.0 |
| Magazine | `SetRememberedAmmoInClip` (`0x1012f850`) | Capped at `GetMaxAmmoInClip`; the gun loads this when drawn |
| Spare | `CInventoryViewPawn::SetAmmo` (`0x10125f70`) | Sets the pool of that ammo type exactly, with no cap |
| Draw | `ForceSelectWeapon` (`0x1012b9b0`) | Skipped while the inventory is locked (`+0x50`); does nothing if a gun of the class is already out |

The inventory is locked where guns are put away: `CInventoryViewPawn::LockInventory` sets the byte as a
door into a weapon-safe area opens, as the bedroll is used, under water and from Lua's `SetNoWeaponMode`.
While it is set `SelectWeapon` (`0x1012d670`) refuses, so the number keys draw nothing, and a gun picked
up goes into the inventory without being drawn **(RE-verified on the server and Steam)**.

`DropWeapon` returns the new pickup's `CPickupWeapon`. The pickup comes from
`SpawnPickupFromArchetype` (`0x1012c240`, server `0x08ffd310`): 1 m in front of the chest, upright at
the pawn's yaw, thrown at 3.5 m/s the way the pawn looks, or dropped at the chest with no speed when
a wall is within 1.5 m. Its spin is zero, so a flat gun can land on its edge and stay there. Both go into
the start state of its `CRigidPhysComponent` (class id at `0x10fdeecc`): vtable `+0x114` returns it,
velocity at `+0x5C`, spin at `+0x68`, a flag at `+0xB7` that applies them; written before the body's
first step, they are what it starts with **(RE-verified)**.

Drawing a gun (`SWeaponImpl::OnEquip`, server `0x08f49d00`) sets its magazine to the rounds it
remembers, taking from the pool whatever `RememberedAmmoOverflow` does not cover.
`SetRememberedAmmoInClip` sets both, so nothing is taken. A gun without clips first remembers its whole
pool and empties it, so its rounds are in the pool while holstered and in the magazine while drawn.

A gun already in hand has loaded its magazine, so `SetAmmoInClip` (`0x1012e960`) sets it, with no cap.
`ForceAmmoInClip` (`0x10130060`) does the same and rolls for a jam, as a reload does.

Reliability is not a fraction. The gun's state constructor (`0x10130260`) starts both it and
`MaxReliability` at 1000, and a shot takes `MaxReliability ÷ iClipsForSelfDestruct ÷ magazine` off it,
so setting a new gun to 1 leaves it a few shots from breaking **(seen in game)**. Anything meant as a
share of a gun's life multiplies `MaxReliability`, as the game does at `0x1069bb80` with 0.75 and 0.25.

A class id is the CRC-32 of `primary`, `secondary` or `special`, indexed by `selCategory` in the table
at `0x10f93390`. The class is not always the one in the archetype's name: `weapons.Special.M1903` is a
primary and `weapons.Special.Flare_Gun` a secondary **(from the entity library)**.

Two limits come from the properties. `GetMaxAmmo` (`0x1012f820`, on the gun) is `iMaxAmmo` for the
difficulty plus any `MaxAmmo` bonus, and `AddWeapon` makes it the cap of the gun's ammo pool.
`GetMaxAmmoInClip` (`0x1012f830`) is `iAmmoInClip`, or `GetMaxAmmo` when `bUsesClips` is false, which
only the LPO-50 sets.
