---
sidebar_position: 8.7
---

# Interactive objects

How the player uses things in the world: doors, crates, cases, beds, save points, terminals, guns,
vehicles and the rest. The first half explains the mechanism and surveys every retail kind of
interaction. The second half gives three ways to make a new one, cheapest first, with a lever, a
radio and a readable note as examples.

Marks: **(proven)** seen in a running game; **(RE-verified)** read in `FarCry2_server`'s code;
**(seen in data)** read in the retail files; **(inferred)**; **(untested)**. Nothing on this page has
been run in game. Counts are over the 250 sectors of `w1_b_2`.

## How "use" works

1. **The player asks every entity in front of him.** `CPawnInteractionMonitor` (a component on the
   player) sends each candidate a `CEntityEventIsUsable` event. Every component on that entity sees
   it, and a component that wants to be used answers with "usable", a **usage string** and a
   position (`IsUsableEntity`, `0x08fe2ff0`; `GetUsableEntitiesInFrontOfPlayer`, `0x08fe31b0`)
   **(RE-verified)**. The monitor rescans every 0.1 s and keeps the winner at `+0x18` as a 64-bit
   entity handle, both halves `0xFFFFFFFF` when nothing is in reach; the HUD's prompt and the use
   below read that same handle. It scans only while the live action map binds `use`. With no other
   candidate it asks the player's own `CPawnBeautifierComponent`, which then becomes the target. The
   field at `+0x14` is a proxy that falls back to the entity under the reticle, usable or not
   **(RE-verified)**. `mods/weapon-customization` opens its selector on a use while the handle is none.
2. **The usage string picks a HUD icon.** `CFCXMainHudUI::CheckInteraction` (`0x08a604d0`) hashes the
   string and asks the HUD's prompt manager for a prompt of that name. If there is none, it falls
   back to a default **(RE-verified)**. The prompts are the `<hudprompt>` entries in
   `ui\…\hud.mgb.desc`: `interact` (the hand), `switchweapon`, `watch`, `ratchet`, `ied`, `map`,
   `reload` and a few more **(seen in data)**. Retail usage strings such as `door`, `USE M249` and
   `Pick LandMine` match none of them, so they show the default, which is the hand **(inferred)**.
   **A prompt is an icon, never text.**
3. **Pressing use** sends the entity `CEntityEventOnUsed`, which the answering component handles
   **(RE-verified:** both event names are in each answerer's code**)**. The entity then raises a
   **`Use`** event that event links (`InputEvent = Use`) and Domino callbacks (`"Use"`) listen to
   **(seen in data)**.

Fifteen places in the engine call the event's `SetUsable` **(RE-verified)**:

- **Named by their own strings:** the ladder ("Climb Ladder"), the mounted weapon ("bound mounted
  weapon"), a climbing helper (`CheckClimb`, `TryClimb`), and the multiplayer flag ("Take flag").
- **Inside a known class's code**, between its constructors and destructors: `CUsableComponent`,
  `CDoor`, `CBedroll`, `CPickup` and its subclasses, `CBazaarComputer`,
  `CProximityTriggerComponent`, `CExplosive` and `CMagicCrate`.
- **By address only (inferred):** the vehicle.
- **The rest:** a generic setter, and one handler at `0x08fc4670` that was not identified.

## Retail interactions

| Interaction | Archetype example | Component that answers use | Prompt | What use does | Persist level | Saved fields | In `w1_b_2` |
|---|---|---|---|---|---|---|---|
| Door | `Interactive.InteractiveDoors.Urbain01_AnimatedDoor01` | `CDoor`, with `CTriggerComponent` and an animated `CCompoundPhysComponent` | `door` → hand | push or pull it open | 3 | `bEnabled`, `UsedOnce`, `LastDoorAction` | 8 |
| Medkit cabinet (health) | `OA_MissionPickups.MissionPickups.MedKit` | `CMedicStation` (an opening pickup) | hand | opens, refills syrettes | 1 | `bOpened`, `bActive` | 10 |
| Ammo crate / pile | `pile_archetypes.PickupPiles.AmmoPile` | `CPickupPile` | hand | refills ammo; also destructible | 1 | `Destroyed`, `bActive` | 2 |
| Loose ammo, syrette, water | `pickups.Ammo.Small_Ammo_Pickup`, `pickups.Health.Syrette` | `CPickupMultipleAmmo`, `CPickupAmmo`, `CPickupHealth` | hand | take it | 1 | `bActive` | |
| Weapon on the ground | `pickups.Weapons.AK47_new` | `CPickupWeapon` | `switchweapon` | swap weapons | 1 or 3 | ammo, `Reliability` | |
| Mine, pipe bomb | `weapons.Explosives.IED_Base.IED_Mine` | `CExplosive` | `Pick LandMine` → hand | take it | 2 | the explosive's state | |
| Diamond briefcase | `OA_MissionPickups.MissionPickups.DiamondBriefcase_LVL1` | `CPickupDiamond` (an opening pickup with a beeper) | hand | opens, pays `nDiamonds` | 3 | `bOpened`, `bActive` | 15 |
| Tape, courier pouch | `OA_MissionPickups.MissionPickups.CarverTape` | `CPickupMissionItem` | hand | take it; graphs listen with `PickupListener` | 3 or 1 | `bNeverPicked` | |
| Cell tower panel | `OA_MissionPickups.MissionPickups.CellTowerPanel` | `COpeningPickup` | hand | the phone contract ([mission page](./authoring-a-mission.md#worked-example-a-phone-assassination)) | 3 | `bOpened` | |
| Bedroll | `Interactive.Save.BedRoll` | `CBedroll` | `watch` | sleep and pass time | none | `bEnabled`, `savedTimeScale` | |
| Save point | `ProximityTrigger_11` (placed, no archetype) | `CProximityTriggerComponent` with `bUsable` | hand | its `Use` link sends `CMissionHandlerEvent._SaveGame` | 3 | `bEnabled`, `Usable` | 1 |
| Bus station | `ProximityTrigger_BusStation_W1B2toHub` | `CProximityTriggerComponent` with `bUsable` | hand | a Domino graph listens to `Use` | | | 4 |
| Weapon shop computer | `Interactive.Computer.BazaarComputer` | `CBazaarComputer` | hand | opens the shop menu | none | | |
| Safe-house weapon crate | `Interactive.MagicCrates.PrimaryCrate` | `CMagicCrate` | hand; `CantUseText` when not bought | take a weapon of the crate's category | 1 | | |
| Mounted gun | `weapons.MountedWeapons.M249_SandBags` | the mounted weapon | `USE M249` → hand | mount it | 1 | its implementation | 14 |
| Vehicle | `vehicle.Land.*` | the vehicle | hand | get in | 1 or 3 | driver, health, parts | |
| Ladder | `OA_Ladder.Ladders.LadderDogon14steps` | `CLadder` | hand | climb | 1 | `Users` | |
| Mission document | `props.Props.Folder_AnimReady` | `CUsableComponent` | hand | raises `Use`; a graph decides | 2 | `bEnabled` | |
| Explosive barrel | `OA_Explosives.Explosives.ExplosiveBarrel_NEW` | none | — | not usable: damage drives its `CCompoundPhysComponent` states, two of which explode | 1 | compound state | |
| Destructible prop | 261 archetypes with `CCompoundPhysComponent` | none | — | not usable: damage or events step a state machine | mostly 1 | compound state | |
| Radio | `object_archetypes.Appliances.BoomBoxRadio` | none; in act 2 its `CRadio` plays while it is the radio nearest the player within 25 m ([the radio](#the-radio)) | — | not usable; shooting breaks it | 1 | `bIsPlayingRadio` | |
| Malaria pills | no world pickup | — | — | pills come from scripts: `SetMalariaPillCount`, `GetMalariaPillCount` | | the player's `RemainingPills` | |

Archetypes, components, prompts, persist levels and counts are **(seen in data)**. "Saved fields"
are the members the [component registry](../engine-internals/entity-component-schema.md#flag-bits)
marks as written to savegames **(RE-verified)**.

### The weapon crate

Every weapon crate opens one store, the player's `CPawnMagicCrate` component, whose `Contents` the
crates share. On use, `CMagicCrate::OnEvent` asks `GetWeaponFromCategory` for the carried gun of
the crate's class and `CPawnMagicCrate::ContainsCategory` for a stored one, and signals the player's
state machine: `pick` when only the store has one, `drop` when only the player does, `switch` when
both do. The crate animation's `magic_crate_pick_detach` event then runs `CompleteTransaction`
(Steam `0x106D7130`): `GetWeaponFromInventory` (`0x106D7050`, through `GetWeaponFromCategory`)
names the gun that goes in, which is removed from the inventory into `Contents`, and
`GetWeaponFromCrate` (`0x106D6F80`) the gun that comes out, which `AddWeapon` adds and
`SelectWeapon` draws by its class. Both return an entity proxy through a pointer argument, `RET 4`
**(RE-verified, server build and Steam)**.

### The bed and the watch

A bed does not sleep the player by itself. It equips the **Watch gadget**, and the watch's dial picks the
hour. Marks below: **(RE-verified, Steam)** read in retail `Dunia.dll`; **(RE-verified, server)** read
in `FarCry2_server` only; **(seen in data)**; Steam addresses are RVAs, `FCSE::Uplay` form, with the
server address beside them.

**The bed.** `Interactive.Save.BedRoll` carries `CBedroll` with `bEnabled` (default 1), the time curve
`Curves.Time.TimeElapseCurve`, the time-demo sound `0x004E1F1D` (type 12) with its stop `0x004E1F1F`, and
the mix preset `Exclusive.TimePassing` (hash `0x63276AB2`) **(seen in data)**. No shipped script
disables a bed, and `CanUse` is a stub that answers yes. 64 safehouses reference a bed **(RE-verified,
server)**.

**What use does.** `CBedroll::UseBedroll` (`0x006C1400` Steam, `0x08BA48E0` server, `RET 4`) runs, on
the pawn's inventory view (`GetInventoryView` `0x0007E140`, thiscall on the pawn, `RET`)
**(RE-verified, Steam)**:

1. Remember whether the inventory was already locked (`IsInventoryLocked` `0x001260E0`).
2. If it was not, `BackupCurrentEquipment` (`0x00129F40`); if it was, `UnlockInventory`
   (`0x001260D0`).
3. `SelectGadget` (`0x0012E400`, one stack argument: a pointer to the category id `0x500B4A26`,
   `RET 4`) selects the Watch's category; `GetGadgetFromCategory` (`0x00129DF0`) finds the gadget.
4. Send the gadget the `SetWatchTimeControlMode` event with the bed's entity id.
5. Signal the pawn's state machine `switch` (`0x6FE94B18`).
6. `LockInventory` (`0x001260C0`). It runs even when `SelectGadget` failed.

`RestoreBackupEquipment` is `0x0012B3A0`. A signal goes through `CGOStateMachineDriver::Signal`
(`0x0029DA10`, the CRC passed by value, `RET 4`; the driver is the pawn's vtable `+0x78`).

**What the Watch gadget is.** `gadgets.Equipped.Watch` (entity 331) is a `CGadget` with
`iAnimationValue 24` and `CGadgetUseWatchStrategy` as its use strategy, with unlimited uses and its own
turn sounds **(seen in data)**. The model is `graphics\objects\equipment\watch\watch.xbg` with the bones
`Watch`, `Frame`, `ArrowHours`, `ArrowMinutes`, `Button`, `Ring` and `Am_Pm`; the hands pivot at
`(0, -0.0212, 0)` and the dial faces `-y` **(read from the files)**. The gadget is **not inert**: any
time it is equipped it shows the game's time on its hands. What only a bed gives it is the **control
mode**, in which the dial takes input.

| Strategy member | Server | Steam |
|---|---|---|
| `CGadgetUseWatchStrategy` vtable | | `0x00E9D638` |
| `Update(float)` | `0x0890E3C0` | `0x0072DFD0` (calls `UpdateClock`, `RotateDial`, `UpdateDial` once the wielder is set) |
| `OnEquip` | `0x0890D5D0` | `0x0072DE70` |
| `OnUnequip` | `0x0890D1A0` | `0x0072D450` |
| `OnEvent` | `0x0890DA20` | `0x0072E090` (`RET 4`, returns a bool) |
| `UpdateClock` | `0x0890D450` | `0x0072DB20` |
| `UpdateDial` | `0x0890E220` | `0x0072D7B0` |
| `RotateDial(float)` | `0x0890CC00` | `0x0072D4F0` |

`Update`, `OnUnequip` and `OnEvent` are not functions Ghidra defines on Steam; their addresses are the
vtable's slots 4, 16 and 17 **(RE-verified, Steam)**.

Fields (server offset, Steam offset **(RE-verified, Steam; server by shape)**): the gadget `+0x38` on
both; the bed's entity id `+0x4C`, `+0x50` server and `+0x50`, `+0x54` Steam; the hour, minute and dial
bone indices `+0x54`, `+0x58`, `+0x5C` server and `+0x58`, `+0x5C`, `+0x60` Steam; the animation
parameter written to float slot `0x2F` `+0x60` and `+0x64`; the crank input (a signed speed, 0 when
idle) `+0x64` and `+0x68`; the dial angle in radians `+0x68` and `+0x6C`; the hand position, 0 to
1.9537, `+0x6C` and `+0x70`; the offset from now in radians, clamped 0 to 2π, `+0x70` and `+0x74`; the
hour fraction `+0x74` and `+0x78`; the minute fraction `+0x78` and `+0x7C`; the **control mode** (1 when
a bed set it) `+0x7C` and `+0x80`.

**How it draws the clock.** `UpdateClock` takes the game's time and writes the hour hand as
`(h % 12 + m / 60 + s / 3600) / 12` of a turn and the minute hand as `m / 60` of a turn, onto the
hand bones. `UpdateDial` turns the dial bone about its local Y by the dial angle. `OnEquip` writes the
animation integer `0x2C` (the `EquipmentVariation`, which is the control mode: 0 plain, 1 bed), signals
the pawn `hold_watch` (`0x312CB89C`), and in control mode only pushes the stock **`watch` action map**
(id `0x500B4A26`; it imports `common_basic`, `weapons`, `common_watch` and `system`) on the player's
terminal and registers the dial's input listener; it then starts the dial at the current hour plus one
hour (π/6 rad). In that map **A and D turn the dial** (`rotate_dial`), **E or the left button**
sends `usegadget` and **Esc or the right button** sends `skip_sleep`; there is no walking. The listener
(`CWatchInputListener::Execute`, `0x0072D140`) answers `rotate_dial` alone and writes the crank input.
`RotateDial` adds the crank times 6 rad per second to the offset, so the dial covers 0 to 12 h, drives
the animation parameter from the hand position, and signals `adjust_hand_on_watch` or
`adjust_hand_on_watch_back` while the hand moves **(RE-verified, Steam; the 6 rad per second from the
server)**. `OnUnequip` pops the map, unregisters the listener and clears the mode.

**The state machine's part.** In `fcxequipment.gosm.xml` the weapon-switch states go to `EquipWatch` or
`IdleWatch` on the `hold_watch` signal; `IdleWatch` plays the breathing layer and goes to
`AdjustHandOnWatch` and back on `adjust_hand_on_watch(_back)`. `IdleWatch` is in no group of
`weapons.gosm.xml`, `AllowWeaponSwitch` among them, so a weapon's or the map's key does nothing while
the watch is held, though the `watch` action map binds them through its `weapons` import. In `bedroll.gosm.xml` the group
`IdleWatchGroup` holds the idle and answers two inputs **(read from the files)**:

- **`usegadget` -> `use_watch`** into `Sleep`: `FadeOut`, `Holster`, `Show time demo`, `Wakeup`,
  `Savegame`, back to idle. Only the `FadeOut` state sends `use` to the gadget. The gadget's
  `OnEvent` turns `use` into `WatchActivated`, with the dial angle over 2π, sent to the bed, then
  restores the equipment unless the inventory is locked. `Show time demo` waits for the pawn to be
  signalled `success`, which `WakeUp` sends.
- **`skip_sleep`** into `NoSleep`: `FadeOutNoSleep` (0.1 s, no screen fade), `HolsterAbort`, back to
  idle. Nothing in these states restores the equipment or unlocks the inventory when no bed was
  used.

**A watch raised without a bed locks up on `use`.** The pawn takes `use_watch` first, the gadget has no
bed to send `WatchActivated` to, and `Show time demo` waits forever for a `success` nobody sends. In the
mode without a bed the watch is only safe to leave with `skip_sleep` **(read from the files; the
lock-up is derived, not run)**.

**What the bed does with the dial.** `CBedroll::OnEvent` (`0x006C18C0` Steam, `0x08BA4CF0` server,
`RET 4`; the Steam function is not one Ghidra defines, and starts `83 EC 7C 53 8B 9C 24 84 00 00 00`)
handles `WatchActivated`, `ActivateSleep`, `WakeUp`, `Save` and `SaveFinished` by name. On
`WatchActivated` it turns the angle into a wake hour, `round(angle / 2π * 12 * 60)` minutes, and pushes
it forward by 12 h until it is ahead of the clock, so the longest sleep is 12 h. On use it asks
`CFCXRegionManager::IsSafeHouseBedroll` (`0x0887EFA0` server) and, for a safehouse's bed, calls
**`KillMercAroundSafeHouse`** (`0x0887ED70` server; Steam `CAIWorld` `0x0095B430`, `RET 4`) once. It
kills every `CPawnAgent` of armies 0 and 1 (the armies at `world + 0xB0` and `+0xB4`) within **30 m** of
the safehouse (the constant `30.0` at `0x00E9E37C`), through `CArmy::KillMercAroundPos` (`0x0092F830`).
The agent list is at `army + 0x68`, count `+0x6C`; agents are skipped when `[agent+0x9E0]`, `[agent+0x69C]`
or `[agent+0x208]` is set **(RE-verified, Steam; server for the bed's caller)**.

**Sound.** The `ActivateSleep` branch of `CBedroll::OnEvent` starts the sleep (`StartSleeping`), plays
the time-demo sound through the sound system (`GetSoundSystem` `0x006215B0`, `PlaySound` at its vtable
`+0x9C`) and applies the mix preset (`CMixingManager::ApplyPreset` `0x006281F0`, manager `*(0x01648F3C)`,
`RET 8`). The `Save` branch plays the stop sound `0x004E1F1F`, removes the preset (`RemovePreset`
`0x00628370`) and clears the flag; **a sound here is stopped by playing its stop id**, there is no handle
call **(RE-verified, Steam)**.

**Nothing protects the sleeper.** No call in `UseBedroll`, `StartSleeping`, `UpdateSleep` or `WakeUp`
sets invincibility, hides the player or silences the AI. Only the day clock runs fast; the world
around the bed runs at normal speed **(RE-verified, server)**. The two flags that would protect a
player are on the game profile ([cheat flags](../engine-internals/cheat-flags-and-economy.md#ignoreplayer-and-invincibility)).

**The raise banks.** The Watch's first-person clips are in
`graphics\characters\_common\animations\equipment\equipped_gadget\watch\`, prefix `1stge_uppb_`, one
rig for all ten player sets **(seen in data)**:

| Bank | Used by | Length | Keys |
|---|---|---|---|
| `draw_+000fw_watch_i1` | the raise, `EquippedWeapon` 24, `EquipmentVariation` 0 | 14 frames, 32 Hz | both arms |
| `draw_+000fw_watchbedroll_i1` | the same with variation 1 | 27 frames, 31 Hz | both arms |
| `holster_+000fw_watch_i1` | the lowering, `EquippedWeapon` 24 | 16 frames, 32 Hz | both arms |
| `idle_+000fw_watch_i1` | the breathing layer, **for both variations** | 182 frames, 30 Hz | left arm and fingers, `R UpperArm`, `R Forearm`, `R Hand` |
| `rotate_+000fw_watchbedroll_i1` | the `Pawn_Generic_Draw` layer in variation 1, scrubbed by the dial parameter (time source 47) | 27 frames, 31 Hz | the right arm only |
| `transitionccw_` and `transitioncw_+000fw_watch_i1` | `AdjustHandOnWatch` and back | 19 and 25 frames, 31 Hz | the right arm only |
| `agree_+000fw_watchbedroll_i1` | `Pawn_Generic_Gadget`, the confirm | 58 frames, 30 Hz | both arms |

Every bank carries the participant `watch` on `L Hand`; all but the plain draw and the confirm carry it
on `R Hand` too. The twist bones of the forearms are keyed in none of them. A layer that ships a file
under a bank's own name replaces the bank, with no MOVE or dependency change **(seen in data)**.

### What persists

A field marked "saved" reaches the save only if the entity itself is saved. A world-placed entity is
saved at `CPersistComponent` level 2 and up, and at level 1 only when the persistence budget is -1
([garrisons](../engine-internals/ai.md#garrisons-and-patrols)) **(RE-verified)**. So:

- **Level 3 or 2 keeps its state:** opened diamond cases, doors, mission items, the save trigger, a
  used document.
- **Level 1 resets when its sector reloads:** medkit cabinets, ammo piles, loose ammo, mounted guns.
  This is why a cabinet is full again when you return **(inferred)**.
- **Mission-layer states** are saved separately, in the save's `MissionManager` list
  ([campaign state](../file-formats/savegame.md#campaign-state-outside-the-entities)) **(RE-verified)**,
  so anything a layer switch did survives a reload.

## Three ways to build a new one

### Way 1: a usable trigger and an event link (data only)

The retail save point is the template, and it needs no script. It is an invisible box entity with
three components **(seen in data)**:

```xml
<object type="CTriggerComponent"><value name="static" type="Bool">True</value></object>
<object type="CProximityTriggerComponent">
  <value name="bEnabled" type="Bool">True</value>
  <value name="vectorSize" type="Vector3"><x>1</x><y>1</y><z>1</z></value>
  <value name="bUsable" type="Bool">True</value>
  <value name="selUsableBy" type="UInt32">2</value>          <!-- PlayerOnly -->
  <value name="sUsageString" type="String"></value>          <!-- empty: the hand -->
  <object type="UseRestrictions">
    <value name="bLookAtCheck" type="Bool">True</value>
    <value name="fMaxDifLookAt" type="Float">0.3</value>
    <value name="bAngleCheck" type="Bool">False</value>
  </object>
</object>
<object type="CPersistComponent"><value name="selLevel" type="UInt32">3</value></object>
```

plus a `CEventComponent` whose link fires on **`InputEvent = Use`**. The visible object is a
separate prop placed in the same spot. What the link sends decides what the object does. These
event classes appear in retail links **(seen in data)**:

| Event class | `hidEventName` | Does | Good for |
|---|---|---|---|
| `CMissionHandlerEvent` | `_SaveGame` | saves the game | a save point |
| `CMissionHandlerEvent` | `_MissionSetState` | `Game:MissionSetState(missionName, state)`: switches a mission layer | a lever that opens a gate |
| `CMissionHandlerEvent` | `_SetTimeOfDay`, `_Game_PlayBinkVideo`, `_Game_PlaySequence`, `_SetWaterLevel` | the matching `Game` call | a clock, a TV, a sluice |
| `CSoundEvent` | `PlaySound` | plays `sndSound` on the target | a radio that plays a clip |
| `CLightEvent` | `ActivateLight`, `DeactivateLight` | switches a light | a light switch |
| `CCompoundPhysChangeStateEvent` | `ChangeState` | steps a compound object to its next state | a breakable that falls apart on use |
| `CCompoundPhysForceStateEvent` | `ForceState` | jumps a compound object to state `nIndex` | |
| `CNewParticlesSystemStartEvent` / `StopEvent` | `PlayParticles` / `StopParticles` | starts or stops an emitter | smoke, sparks |
| `CMapElementEvent` | `Available` | changes a map marker | reveal a place on the map |

**`CMissionHandlerEvent` runs Lua.** Its name `_X` calls `Mission:Event__X` in
`scripts\missiontools.lua`. That file is plain Lua, loaded by the engine's `LoadLuaScripts`
**(RE-verified** for the load**; seen in data** for the name rule: `_SaveGame` ↔
`Mission:Event__SaveGame`**)**. Its arguments come from the link's `Parameters`, a small binary-XML
blob. The retail train-station trigger carries:

```xml
<Parameters missionName="Missions/HubAiDensity/Capitol/TrainStation" state="1" />
```

`jackall-cli rml decode` reads such a blob and `rml encode` writes one. That attributes arrive in
the handler's argument order is **(inferred)** from the matching names (`missionName, state`).

Tools: the JackAll Map tab places the trigger, the prop and the link; the parameter blob is
hand-made with `jackall-cli rml`. Everything in this way is **(untested)** by this project, but every
piece of it ships in retail data.

### Way 2: your own handler in `MissionTools.lua`

Way 1 with a new event name. Add a function to `scripts\missiontools.lua`:

```lua
function Mission:Event__MyMod_ReadNote(title, text)
    CGameMessageBoxHelper_GetInstance():CreateTutorialMessageBox(title, text, "", Mission, "Event__MyMod_NoteClosed");
end
function Mission:Event__MyMod_NoteClosed()
end
```

and link `Use` → `CMissionHandlerEvent._MyMod_ReadNote` with
`<Parameters title="MYMOD_NOTE_TITLE" text="MYMOD_NOTE_TEXT" />`. The call is the one the
`PopUpTutorialMessageBox` node makes **(seen in data)**.

The small hint at the top centre that does not pause the game is
`CreateFloatingTutorialMessageBox(id, object, "Method")`: a `Tutorial` string id, then the callback
object and its method name, and it returns the hint's id for `HideFloatingTutorialMessageBox(id)`.
It stays until hidden, one at a time, and a new one replaces the shown one. Its text's `{signal}`
tokens become the bound keys. An id missing from the string table shows an empty band, not the id
**(seen in game, GOG v1.03)**. The helper is one global (Steam `0x1164C258`), and the id of the
floating hint up now is the int at its `+0x18`, `0xFFFFFFFF` for none (`ActiveFloatingTutorialMBoxId`
in its registered properties) **(RE-verified)**. Any Lua global works the same way:
`Game:AddDiamonds`, `SetMalariaPillCount`, `CGameMissionMgr_GetInstance()`. **(untested)**

The catch: `MissionTools.lua` ships whole, so two mods that both add handlers replace each other's
file. Keep handlers few and prefixed, or use way 3.

### Way 3: a Domino graph

For anything with state: an on/off toggle, a count, a second step. Two nodes listen for use:

- `ProximityTrigger` on a usable trigger: control-outs `Enter`, `Leave` and **`Use`**. 121 retail
  graphs use it, the bus stations among them **(seen in data)**.
- `UsableEntity` on any entity with a `CUsableComponent`: `StartListening`, then **`OnUse`**.
  `SetAsUsable` and `SetAsUnusable` send `CUsableComponent_Enable` and `_Disable`, and `SetSize` calls
  `SetUsableEntitySize`. No retail graph uses this node **(seen in data)**.

Keep the graph's state in `Globals` so it is saved
([script state](../engine-internals/domino-scripts.md#script-state-in-the-savegame)), and host the
graph as in [route C of the mission page](./authoring-a-mission.md#route-c-a-contract-outside-the-shipped-graph).

## Recipes

### A lever that opens a gate

Way 1, no script:

1. Put the gate (any prop; a checkpoint barrier or a wall section) in a new mission layer,
   `Missions/MyMod/GateClosed`, declared in `<world>.game.xml` with default state on. Tools: a JackAll
   `game.xml` mission fragment, and the Map tab with `_layout.xml` for the layer.
2. Place the lever prop, and a usable trigger around it copied from the save point.
3. Link the trigger's `Use` to `CMissionHandlerEvent._MissionSetState` with
   `<Parameters missionName="Missions/MyMod/GateClosed" state="0" />`.

The gate disappears when the lever is used, and stays gone after a reload because layer states are
saved. There is no animation: retail's gates and barriers have damage states, not open and closed
ones. An animated gate needs a compound object with an "open" state, which is new model work.
**(untested)**

### A radio you switch on

- **One-shot (way 1):** a usable trigger beside a radio prop, linked `Use` → `CSoundEvent.PlaySound`
  with your `sndSound`, targeting the radio entity. Copy the retail link's `sndtpType 11`,
  `bAssignOnEntity True` and `bInterruptible True`. It plays the clip each time it is used; it cannot
  switch off.
- **On and off (way 3):** `ProximityTrigger.Use` toggles a flag in `Globals` and either plays the
  sound with `PlaySound` or stops it. The retail `CRadio` cannot be driven per radio from data:
  it answers no event, and only the radio manager switches it, by distance (see
  [the radio](#the-radio)).

### The radio

A boombox with a `CRadio` component plays by itself while the player is near **(RE-verified**,
in `FarCry2_server`**)**:

- **Only the radio nearest the player plays, and only within 25 m.** Every update,
  `CRadioManager::Update` clears `bIsPlayingRadio` on every radio, finds the one nearest the player,
  and sets it again if that one is closer than 25 m (squared 625). A radio whose flag is clear
  stops its sound at once (`CRadio::StopPlaying`).
- **It alternates music and talk.** `CRadio::ChangeBroadcast` picks a random track from `Music`,
  then a random one from the act's news and Liberation Radio lists (`Act1News` and
  `Act1LiberationRadio`, or the `Act2` pair from act 2), then music again. `CRadio::Update` plays
  the `Bumper` jingle between two picks.
- **`EnableRadioBroadcast(bool)` only changes act 2's talk.** With it off, act 2 picks from
  `Act2News` alone; act 1 ignores it. `CRadio::BroadcastStatusChanged`, which the manager calls when
  it changes, does nothing.
- **A broken radio** (its compound object's broken flag set) plays `NoMoreBroadcast` once, and
  nothing else.
- **It answers no event.** `CRadio::OnEvent` handles only the editor's
  `CExportWorldDependenciesEvent`.

`object_archetypes.Appliances.BoomBoxRadio` carries the `CRadio` in `world2`'s entity library,
which act 2 reads, and in the multiplayer and editor libraries. `world1`'s, which act 1 reads, has
none, so act 1's boomboxes are silent **(seen in data)**. The lists hold eleven music tracks
(`0x004F0058` to `0x004F0062`), two news reports per act and four Liberation Radio broadcasts per
act; the bumper is `0x004F0056`, and all of them play as sound type 19 (`Radio`).

### A readable note

- **Way 2:** the `_MyMod_ReadNote` handler above, with the title and text as `oasisstrings` keys
  added through `oasisstrings.fragment.xml`.
- **Way 3:** `ProximityTrigger.Use` → a `PopUpTutorialMessageBox` node with `TitleLocId`,
  `TextLocId` and `ButtonLocId`.

The prompt is the hand. A "Read" label would need a new `<hudprompt>` with its own icon in
`hud.mgb` (a JackAll `.mgb` fragment) and that name in `sUsageString` **(untested)**.

### A pickup that gives malaria pills

Way 2: a handler that calls `SetMalariaPillCount(GetMalariaPillCount() + 1)` and hides the prop by
switching its layer off with `Game:MissionSetState` (or way 1's `_MissionSetState` on a second
link). **(untested)**

### A paper the player keeps

Copy the Predecessor's envelope, `MissionPickups.PartnerMissionEnvelope`, a `CPickupMissionItem`.
Give it another model in its descriptor and graphic component, and persist level 3 so that it stays
picked. `CPickupMissionItem::Pick` (Steam `0x106C8040`) runs the base pickup's `Pick` with a copy of
the picker, then clears `bActive` (`+0x15`) and `bNeverPicked` (`+0xD1`) **(RE-verified)**. When the
item has a string at `+0xC8`, it then hands something built from it to the picker's entity
**(inferred)**. What the player carries afterwards is up to a plugin. Inventory Overhaul hooks `Pick`
and gives the item named by its archetype's FCSE entity data (`mods/tales-of-africa/papers.py`,
`mods/inventory-overhaul/src/pickups.cpp`). It is placed by a sector fragment in `main` **(untested in game)**.

## What needs an FCSE plugin

Data and Lua cover any use that **triggers something**. These need engine code:

| Want | Why data can't | Plugin approach |
|---|---|---|
| **A text prompt** ("Read note", "Turn on radio") | prompts are icons chosen by name; the HUD has no text field for them | write the text into a HUD element when `CheckInteraction` picks the entity |
| **Hold to use**, a progress bar, a use that takes time | the use step is one event | a component that answers `IsUsable` and runs its own timer |
| **The player's hands doing something** (a first-person animation on use, like doors and ladders) | those animations belong to the answering C++ components | a component that drives the player's animation, or reuse of an existing one |
| **Carrying or moving an object** | no retail component does it | new component |
| **Per-radio on/off of the retail `CRadio`** and its broadcast list | no event or Lua call reaches one radio | call `CRadio`'s methods from a plugin |
| **A new kind of pickup reward** with its own HUD feedback | pickups are fixed C++ classes | new component; or way 2 for the reward without the feedback |
| **Changing use range or angle for every object** | `CPawnInteractionMonitor`'s query is code | detour the monitor |
| **Per-object state richer than a layer or `Globals`** | | FCSE entity data ([persistence](./persistence.md#fcse-entity-data-per-entity)), already working |

A new answering component is the general plugin route. FCSE already registers a component class
with the engine's factory ([ABI](../engine-internals/fcse-entity-data-abi.md)); giving it an
`OnEvent` that answers `CEntityEventIsUsable` is the missing piece.

## Open questions

- Which `<hudprompt>` the fallback actually picks, and what the `IsUsable` answerer at
  `0x08fc4670` is.
- Whether a `CUsableComponent` entity's `Use` reaches event links as well as Domino callbacks. Retail
  data has no such link to copy.
- Whether `CMissionHandlerEvent` passes `Parameters` attributes by order or by name.
- What `Game:MissionSetState`'s `state` values mean beyond 0 and 1.
- What prop stands at the retail save trigger (1297.5, 3120.9) in `worldsector3860`.

## Cheapest next experiments

One launch each of the GOG install (`"C:\Games\Far Cry 2\bin\FCSE.exe"`), on a world-1 save, with the
console on `~`. Do not save afterwards.

1. **The handler path, no files.** Stand in `SafeHouse_15` (world 1, about x 1339, y 3230; see the
   [engine experiments](../engine-internals/data-to-live-object.md#1-switch-a-layer-from-the-console)) and
   type `#Mission:Event__MissionSetState("Missions/SafeHouse/Upgrades/W1/Level_06", 1)`. Expect the
   upgrade's medkit cabinet to appear. That proves `MissionTools.lua`'s handlers and the `state`
   value, which the lever recipe rests on.
2. **The note pop-up, no files.**
   `#_t={Event_Continue=function() end}; CGameMessageBoxHelper_GetInstance():CreateTutorialMessageBox("BSQ03_01_NBM_01","BSQ03_01","",_t,"Event_Continue")`.
   Expect a tutorial box titled "Destroy the ammo pile inside the Ranch House." with Flora's journal
   line as its text. That proves the readable-note call.
3. **A data-only lever.** One layer: a usable trigger copied from `ProximityTrigger_11` into
   `SafeHouse_15`'s sector 4020, linked `Use` → `_MissionSetState` with
   `<Parameters missionName="Missions/SafeHouse/Upgrades/W1/Level_06" state="1" />`. It needs no new
   layer, since it reuses the retail one. Expect the hand icon on the spot, and the cabinet appearing
   when you use it.
