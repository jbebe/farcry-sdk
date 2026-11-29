---
sidebar_position: 11
---

# What a Mission Script Can Do

:::info[RE-verified]
Read from all 234 `domino\system\` nodes and the 369 user graphs the game plays, with every Lua
binding `Dunia.dll` registers (Steam build), the engine functions that send each event a node waits on,
their class names in the symbolized `FarCry2_server`, and the decoded brains. The tables come from
`tools/fc2re` (`DumpLuaBindings.java`, `domino_census.py`, `DumpScriptEvents.java`).
:::

A mission graph acts on the game only through the [system nodes](./domino-scripts.md) it registers.
Across the 369 graphs the game plays (tester skips, sandboxes and trade-show demos left out), the only
engine function a graph calls itself is `PathID`: every action, every wait and every state goes
through one of 234 nodes. The nodes are therefore the whole surface a change can break in a mission.

A mission softlocks when a graph waits for something that no longer happens, or when a node acts on
a state a change has moved. This page lists what each node waits for, does and leaves set. The
mission names in the tables are only hints where a node is used: the node is what a change reaches.

## How a node reaches the engine

- **Engine calls.** A node calls Lua bindings, each registered through
  `RegisterLuaBinding(namespace, name, handler)` (`0x102aa850`), 281 in all; see
  [the Lua API surface](./lua-api-surface.md). In the project's Steam `Dunia.dll` each handler is a
  function named `Lua_<Name>` (a manager's method: `Lua_<Class>_<Name>`), so a walk up the callers of
  an engine function ends at the bindings that reach it.
- **Component events.** `SendRegisteredEventToEntity`, `SendCommandEventToEntity` and
  `QueueCommandEventToEntity` send a named event to an entity's components: `CDoor_Enable`,
  `CVehicle_SetAsIndestructable`, or an order such as `MoveTo` for a character's brain.
- **Waits.** `RegisterEventCallback(entity, self, handler, "<event>")` makes a node's delayed output
  fire when the entity sends that event, and only then. Other waits: an entity loading (`OnSpawn`) or
  going (`OnRemove`), a script message, a timer on the game clock, a cinematic's clock, the player's
  answer to a message box, a tutorial's end, a bark bank loading, and the buddy manager's listeners.
- **Who sends an event.** Engine code, or a brain: 129 `CTaskSendDominoEvent` tasks in
  `buddyworkspace`, `playerbrain`, `specialcharacter` and `mercbrain` send events by name. A
  character's order is a round trip: the node sends a command (`MoveTo`, `PlayAnim`, `ShootAtTarget`,
  `CheckProximityRadius`) to the character's brain, the brain carries it out and sends the event
  back. A change to how characters move, animate, see or fight reaches every such wait.
- **What a save keeps.** Registered callbacks, listeners and delays are saved with the Domino entity
  ([Script state in the savegame](./domino-scripts.md#script-state-in-the-savegame)), so a wait
  outlives a save and load. Whether the engine state a node sets (HUD mode, action map, environment
  overrides) is saved is not traced.

## Waits: what a mission can be left waiting for

Each row is an event a node's delayed output waits for. A change that keeps the sender from sending
it leaves every graph waiting there. **Sent by** gives the classes that name the event in
`FarCry2_server`, the `Dunia.dll` (Steam) functions that name it, and the brain tasks that send it,
with their count. **Graphs** counts the played graphs that use the waiting nodes.

### A character finishing an order

| Event | Waited on by | Sent by | Graphs |
|---|---|---|---|
| `MoveToStarted` | `MoveTo` | brain `buddyworkspace` (1), `playerbrain` (1), `specialcharacter` (1) | 9 |
| `MoveToFinished` | `MoveTo` | brain `buddyworkspace` (2), `playerbrain` (2), `specialcharacter` (2) | 9 |
| `MoveToFailed` | `MoveTo` | brain `buddyworkspace` (2), `playerbrain` (2), `specialcharacter` (2) | 9 |
| `MoveToStopped` | `MoveTo` | brain `buddyworkspace` (1), `playerbrain` (1), `specialcharacter` (1) | 9 |
| `DominoAnimStarted` | `PlayAnim`, `PlaySyncAnim` | Dunia `0x1096ddd0`, `0x10973c60`; brain `buddyworkspace` (1), `playerbrain` (1), `specialcharacter` (1) | 90 |
| `FinishingSoonPlayAnim` | `PlayAnim`, `PlaySyncAnim` | Dunia `0x10965d50`, `0x10973c60` | 90 |
| `FinishedPlayAnim` | `PlayAnim`, `PlaySyncAnim` | Dunia `0x10961e60`, `0x10973c60`; brain `buddyworkspace` (1), `playerbrain` (1), `specialcharacter` (1) | 90 |
| `InterruptedPlayAnim` | `Interrupt Anim` | Dunia `0x1096db80`; brain `buddyworkspace` (1), `playerbrain` (1), `specialcharacter` (1) | 37 |
| `AnimationStarted` | `SimplePlayAnim` | Dunia `0x109620d0`, `0x109f9730` | 1 |
| `AnimationFinished` | `SimplePlayAnim` | Dunia `0x109f9730` | 1 |
| `PlayBarkStarted` | `PlayBark` | brain `buddyworkspace` (1), `playerbrain` (1), `specialcharacter` (1) | 49 |
| `PlayBarkFinished` | `PlayBark` | brain `buddyworkspace` (1), `playerbrain` (1), `specialcharacter` (1) | 49 |
| `InterruptedPlayBark` | `InterruptBark` | Dunia `0x109c5d60` | 22 |
| `STPStarted` | `UseSTP` | `CTaskCheckDominoData::DoRun`, `CTaskSmartTerrainExecutor::StartPrimaryActionPlan`; Dunia `0x106973f0`, `0x109aaca0`, `0x109c5d60`; brain `buddyworkspace` (1), `mercbrain` (2), `playerbrain` (1), `specialcharacter` (1) | 12 |
| `STPFinished` | `UseSTP` | `CTaskCheckDominoData::DoRun`; Dunia `0x109c5d60`; brain `buddyworkspace` (1), `mercbrain` (2), `playerbrain` (1), `specialcharacter` (1) | 12 |
| `StartedSpecialCombat` | `DoSpecialCharacterCombat` | brain `buddyworkspace` (1), `playerbrain` (1), `specialcharacter` (1) | 30 |
| `StartedShootAtTarget` | `ShootAtTarget` | brain `buddyworkspace` (1), `mercbrain` (1), `playerbrain` (1), `specialcharacter` (1) | 2 |
| `DefendLocationStopped` | `DefendLocation` | Dunia `0x10973c60`; brain `buddyworkspace` (1), `playerbrain` (1), `specialcharacter` (1) | 2 |
| `DominoEnded` | `StopDominoBrain` | Dunia `0x10973c60`; brain `buddyworkspace` (1), `playerbrain` (1), `specialcharacter` (1) | 17 |

### A character's check of the player or the fight

| Event | Waited on by | Sent by | Graphs |
|---|---|---|---|
| `EnterRadiusGreet` | `CheckProximityRadius` | brain `buddyworkspace` (1), `playerbrain` (1), `specialcharacter` (1) | 36 |
| `ExitRadiusGreet` | `CheckProximityRadius` | brain `buddyworkspace` (1), `playerbrain` (1), `specialcharacter` (1) | 36 |
| `InsideRadiusGreet` | `CheckProximityRadius` | brain `buddyworkspace` (1), `playerbrain` (1), `specialcharacter` (1) | 36 |
| `OutsideRadiusGreet` | `CheckProximityRadius` | brain `buddyworkspace` (1), `playerbrain` (1), `specialcharacter` (1) | 36 |
| `EnterRadiusBeckon` | `CheckProximityRadius` | brain `buddyworkspace` (1), `playerbrain` (1), `specialcharacter` (1) | 36 |
| `ExitRadiusBeckon` | `CheckProximityRadius` | brain `buddyworkspace` (1), `playerbrain` (1), `specialcharacter` (1) | 36 |
| `InsideRadiusBeckon` | `CheckProximityRadius` | brain `buddyworkspace` (1), `playerbrain` (1), `specialcharacter` (1) | 36 |
| `OutsideRadiusBeckon` | `CheckProximityRadius` | brain `buddyworkspace` (1), `playerbrain` (1), `specialcharacter` (1) | 36 |
| `EnterRadiusExit` | `CheckProximityRadius` | brain `buddyworkspace` (1), `playerbrain` (1), `specialcharacter` (1) | 36 |
| `ExitRadiusExit` | `CheckProximityRadius` | brain `buddyworkspace` (1), `playerbrain` (1), `specialcharacter` (1) | 36 |
| `InsideRadiusExit` | `CheckProximityRadius` | brain `buddyworkspace` (1), `playerbrain` (1), `specialcharacter` (1) | 36 |
| `OutsideRadiusExit` | `CheckProximityRadius` | brain `buddyworkspace` (1), `playerbrain` (1), `specialcharacter` (1) | 36 |
| `EnterRadiusBetrayal` | `CheckProximityRadius` | brain `buddyworkspace` (1), `playerbrain` (1), `specialcharacter` (1) | 36 |
| `ExitRadiusBetrayal` | `CheckProximityRadius` | brain `buddyworkspace` (1), `playerbrain` (1), `specialcharacter` (1) | 36 |
| `InsideRadiusBetrayal` | `CheckProximityRadius` | brain `buddyworkspace` (1), `playerbrain` (1), `specialcharacter` (1) | 36 |
| `OutsideRadiusBetrayaln` | `CheckProximityRadius` | **none found** | 36 |
| `InsideRadius` | `EvaluateProximityRadius` | brain `buddyworkspace` (1), `playerbrain` (1), `specialcharacter` (1) | 19 |
| `OutsideRadius` | `EvaluateProximityRadius` | brain `buddyworkspace` (1), `playerbrain` (1), `specialcharacter` (1) | 19 |
| `EnterFOV` | `CheckPlayerInFOV`, `LookAtTrigger` | `CLookAtTriggerComponent::Update`; Dunia `0x100ba890`, `0x100ba980`; brain `buddyworkspace` (1), `playerbrain` (1), `specialcharacter` (1) | 30 |
| `ExitFOV` | `CheckPlayerInFOV` | brain `buddyworkspace` (1), `playerbrain` (1), `specialcharacter` (1) | 16 |
| `IsUnderAttack` | `CheckIsUnderAttack` | brain `buddyworkspace` (1), `playerbrain` (1), `specialcharacter` (1) | 30 |
| `CombatMercFound` | `CheckCombatMercsInRadius` | brain `buddyworkspace` (1), `playerbrain` (1), `specialcharacter` (1) | 11 |
| `NoCombatMercFound` | `CheckCombatMercsInRadius` | brain `buddyworkspace` (1), `playerbrain` (1), `specialcharacter` (1) | 11 |

### A vehicle, convoy or path

| Event | Waited on by | Sent by | Graphs |
|---|---|---|---|
| `FollowScriptedPathFinished` | `AnimalFollowPath`, `FollowPath`, `VehicleFollowPath` | Dunia `0x10a00ef0`; brain `buddyworkspace` (1), `playerbrain` (1), `specialcharacter` (1) | 6 |
| `SuccessfulConvoy` | `ConvoyMission` | `CConvoyMission::SuccessfulConvoy`; Dunia `0x10926fb0` | 4 |
| `FailedConvoy` | `ConvoyMission` | `CConvoyMission::FailedConvoy`; Dunia `0x10927050` | 4 |
| `OnStateChange` | `CompoundObject`, `VehicleDamage` | `CCompoundPhysComponent::BroadcastEvent`, `CRigidPhysComponent::Destroy`, `CVehicleTypeEngine::SetEngineState`; Dunia `0x10107090`, `0x105d7880`, `0x105d79a0`, `0x105e16c0`, `0x105e17b0` | 23 |
| `get in vehicle` | `VehicleListener` | `CVehicle::SVehicleImpl::Attach`; Dunia `0x100e5740` | 2 |
| `get out vehicle` | `VehicleListener` | `CFCXCountersComponentPlayer::OnEvent`, `CVehicle::SVehicleImpl::Detach`; Dunia `0x106a2140`, `0x100e5b40` | 2 |
| `OnDesertChange` | `DesertListener` | `CVehicleAgent::OnEntityMove`; Dunia `0x109557c0` | 1 |

### The player acting

| Event | Waited on by | Sent by | Graphs |
|---|---|---|---|
| `Enter` | `ProximityTrigger` | Dunia `0x100bc020`, `0x100bc330`, `0x105c1730`, `0x1066a740`, `0x1068c9d0` and 1 more | 106 |
| `Leave` | `ProximityTrigger` | `CDominoComponent::OnEvent`, `CProximityTriggerComponent::OnEvent`; Dunia `0x100bc020`, `0x100bc330`, `0x105c1730` | 106 |
| `Use` | `PawnInteraction`, `ProximityTrigger`, `UsableEntity` | Dunia `0x10084c60`, `0x100bc020`, `0x100bc330`, `0x1066f2c0`, `0x1066f430` and 2 more | 133 |
| `Push` | `Door` | `CDoor::UseDoor`; Dunia `0x106c3e20`, `0x106c4040`, `0x10d79a90` | 35 |
| `Pull` | `Door` | `CDoor::UseDoor`; Dunia `0x106c3e20`, `0x106c4040` | 35 |
| `DominoCallbackPickupPicked` | `PickupListener`, `PickupMissionItem` | `CPickup::Pick`; Dunia `0x10147900` | 31 |
| `DominoCallbackMissionItemSpawned` | `SpawnMissionItem` | Dunia `0x109fb380` | 0 |
| `InputDominoMove` | `Input Listener` | `CDominoInputListener::Execute`; Dunia `0x1060be80` | 0 |
| `LeaveFOV` | `LookAtTrigger` | `CLookAtTriggerComponent::Update`; Dunia `0x100ba890`, `0x100ba980` | 14 |
| `call_picked` | `PhoneCall` | `CGadgetUsePhoneStrategy::PickCall`, `CTutorialPhonecall::OnEvent`; Dunia `0x106ea930`, `0x1076ff40` | 14 |
| `call_timeout` | `PhoneCall` | `CGadgetUsePhoneStrategy::CallTimeout`; Dunia `0x106eab10` | 14 |
| `hangup_call` | `PhoneCall` | `CGadgetUsePhoneStrategy::HangUpCall`; Dunia `0x106ea720` | 14 |
| `voice_finished` | `PhoneCall` | `CGadgetUsePhoneStrategy::UpdateVoice`; Dunia `0x106ea4d0` | 14 |
| `DiscoverSupplies` | `AreaScoutingEvents` | `CMajorLocationEntity::DiscoverSupplies`, `CMajorLocationEntity::OnEvent`; Dunia `0x106e7220`, `0x106e7490` | 1 |
| `DiscoverTacticals` | `AreaScoutingEvents` | `CMajorLocationEntity::DiscoverTacticals`, `CMajorLocationEntity::OnEvent`; Dunia `0x106e7220`, `0x106e75a0` | 1 |
| `DiscoverVehicles` | `AreaScoutingEvents` | `CMajorLocationEntity::DiscoverVehicles`, `CMajorLocationEntity::OnEvent`; Dunia `0x106e7220`, `0x106e76b0` | 1 |
| `DiscoverEverything` | `AreaScoutingEvents` | `CMajorLocationEntity::CheckIfFullyDiscovered`; Dunia `0x106e6fa0` | 1 |

### Health, death and destruction

| Event | Waited on by | Sent by | Graphs |
|---|---|---|---|
| `CCounterEvent` | `BuddyHealthEvents`, `HealthEvents` | `CCountersComponentGO::OnEvent`, `CFCXCountersComponent::OnEvent`, `CFCXCountersComponentAI::OnEvent`, `CFCXCountersComponentPlayer::OnEvent`; Dunia `0x1069d840`, `0x106a2140`, `0x10103b30`, `0x10103c00`, `0x10104210` and 3 more | 47 |
| `CounterThresholdCrossed` | `HealthEvents` | `CCounterThresholdCrossedEvent::CCounterThresholdCrossedEvent`; Dunia `0x1072adb0` | 41 |
| `Die` | `HealthEvents` | Dunia `0x1007f8a0`, `0x1069d430`, `0x1069d540` | 41 |
| `BuddyDown_Start` | `BuddyHealthEvents` | **none found** | 6 |
| `BuddyDown_Healed` | `BuddyHealthEvents`, `HealthEvents` | brain `buddyworkspace` (1) | 47 |
| `BuddyDown_Died` | `BuddyHealthEvents` | **none found** | 6 |
| `PlayerDied` | `PlayerHealthEvents` | `CRescueManager::NotifyDominoPlayerDied`; Dunia `0x107af5e0` | 5 |
| `MalariaBlackout` | `PlayerHealthEvents`, `PlayerMalariaEvents` | Dunia `0x10728920` | 5 |
| `OnDestroy` | `CompoundObject` | `CCompoundPhysComponent::BroadcastEvent`; Dunia `0x105e2440`, `0x105e2530` | 21 |

### Groups of soldiers

| Event | Waited on by | Sent by | Graphs |
|---|---|---|---|
| `DominoSocialRegionSwitchedToCombat` | `CheckSocialRegionStatus` | `CSocialRegion::SendSwitchedToCombatMessage`; Dunia `0x10671e80` | 1 |
| `DominoSocialRegionSwitchedToIdle` | `CheckSocialRegionStatus` | `CSocialRegion::SendSwitchedToIdleMessage`; Dunia `0x10671d30` | 1 |
| `DominoSocialRegionAlreadyCombat` | `CheckSocialRegionStatus` | `CSocialRegion::SendAlreadyCombatMessage`; Dunia `0x10671be0` | 1 |
| `DominoSocialRegionAlreadyIdle` | `CheckSocialRegionStatus` | `CSocialRegion::SendAlreadyIdleMessage`; Dunia `0x10671a90` | 1 |
| `DominoWagerCombatStarted` | `BuddyWager` | `CWagerRegion::SendEngagedMessage`; Dunia `0x106729f0` | 3 |
| `DominoWagerSuccess` | `BuddyWager` | `CWagerRegion::SendSuccessMessage`; Dunia `0x106728a0` | 3 |
| `DominoWagerFailure` | `BuddyWager` | `CWagerRegion::SendFailureMessage`; Dunia `0x10672750` | 3 |
| `SocialEngagementDetected` | `DetectSocialEngagement` | **none found** | 0 |
| `SocialEngagementAborted` | `DetectSocialEngagement` | **none found** | 0 |

### Waits that are not engine events

| Wait | Nodes | Graphs | What keeps it from ending |
|---|---|---|---|
| a bark bank loads | `SetMissionBarkBankState` | 111 | a mission's bark bank that does not load |
| the game clock | `Delay` | 123 | a clock held still |
| a cinematic's clock | `SequenceTimer` | 4 | a sequence that does not play |
| an entity loads | 23 nodes, most used `ScriptedScenePrefab` (54), `AnimationPackage` (51), `Add ScriptedSceneParticipant` (36), `LookatTarget` (33), `PlaySound` (27), and `ManageInventory`'s Add inputs (7) | 1 to 54 each | an entity that never spawns: an archetype removed, renamed or failing to load |
| the player answers a message box | the 7 message box nodes | 2 to 12 each | a message box that does not show or takes no input |
| a tutorial ends | `Tutorial` | 9 | a tutorial the player cannot finish |
| a buddy manager listener | `RescueBuddyEvent`, `DefenceReversalLastBuddyEvent` | 1 each | a buddy state that does not change |

### Three waits traced through

- **`FollowScriptedPathFinished`.** `Dunia.dll` `0x10a00ef0` passes the path follower's own
  path-finished event on to the script, and `VehicleFollowPath` fires `Finished` only from it. The
  taxi ride's car in the opening and the characters' `FollowPath` wait on it: a vehicle that never
  reaches the end of its path leaves the graph waiting.
- **`EnterFOV` and `LeaveFOV`.** `CLookAtTriggerComponent::Update` (`0x100ba980`) sends them; its
  `Init` (`0x100ba890`) creates the two events. `LookAtTrigger` waits on them in 14 graphs. For
  `CheckPlayerInFOV` the character's brain sends `EnterFOV` and `ExitFOV` back instead.
- **`Use`.** `CProximityTriggerComponent::OnEvent` (`0x100bc330`) sends `Enter` when an entity comes
  into the trigger, `Leave` when it goes, and `Use` when the player uses inside a trigger that
  `TriggerState` made usable. `ProximityTrigger` waits on them in 106 graphs.

## What the brains answer

A character's brain takes a script's order in one place: a `CTaskCheckDominoData` task under
`DominoBrain_BP1/RunDomino` has one event per order, each wired to a subtree that carries the order out
and sends the replies a node waits for. `specialcharacter`, `buddyworkspace` and `playerbrain` hold
the same 17 orders. Beside them run **standing** subtrees that need no order: they reply on their own
while the brain's script plan runs, among them `CheckProximities`, which answers every radius,
field-of-view, under-attack and combat-merc check. `mercbrain` takes no orders; it only sends the
smart-terrain and shoot replies. A brain-data edit or a change to a task class in a subtree reaches
every node that waits for its replies. **Tasks** counts the subtree, everything reachable from the
order inside `RunDomino`; **Task classes** leaves out the bookkeeping ones (facts, blackboard, waits).

`UseSTP` sends `UseSTP`, and the brains answer smart-terrain actions through `StartSTP` and
`StopSTP`; how the one becomes the other is not traced. `DefendLocation` waits for
`DefendLocationStopped`, which the brains send from their own `DefendLocationStopped` subtree, not
from the `DefendLocation` order's.

| Order | Replies | Sent by | Task classes | Tasks |
|---|---|---|---|---|
| `DefenceReversal` | - | - | `CScannerNewTargetNeeded`, `CScannerPawnSenses`, `CScannerTargetVisible`, `CTaskCheckAmmoStatus`, `CTaskCheckBuildingEntry`, `CTaskCheckIsInDistance`, `CTaskCheckPlayerAction`, `CTaskCheckSpecialMissionBehaviour` and 15 more | 110 |
| `DefendLocation` | `MoveToFailed`, `MoveToFinished`, `MoveToStarted` | `DefendLocation` | `CScannerDead`, `CScannerFireProximity`, `CScannerInFOV`, `CScannerIsAIShootMeObjectValid`, `CScannerIsInDistance`, `CScannerIsUnderFire`, `CScannerNewTargetNeeded`, `CScannerPawnSenses` and 38 more | 1377 |
| `DefendLocationStopped` | `DefendLocationStopped`, `MoveToFailed`, `MoveToFinished`, `MoveToStarted` | - | `CScannerDead`, `CScannerFireProximity`, `CScannerInFOV`, `CScannerIsAIShootMeObjectValid`, `CScannerIsInDistance`, `CScannerIsUnderFire`, `CScannerNewTargetNeeded`, `CScannerPawnSenses` and 38 more | 1385 |
| `DominoEnd` | `DominoEnded` | `StopDominoBrain` | - | 4 |
| `FollowPathStart` | `FollowScriptedPathFinished` | `FollowPath` | `CTaskComputeInterpolatedPos`, `CTaskGetPatrolPath`, `CTaskGetStraightPath`, `CTaskPathFollow`, `CTaskPatrol`, `CTaskSetSpeed` | 36 |
| `FollowPathStop` | `FollowScriptedPathFinished` | `FollowPath` | `CTaskComputeInterpolatedPos`, `CTaskGetPatrolPath`, `CTaskGetStraightPath`, `CTaskPathFollow`, `CTaskPatrol`, `CTaskSetSpeed` | 36 |
| `MoveTo` | `MoveToFailed`, `MoveToFinished`, `MoveToStarted` | `MoveTo` | `CScannerDead`, `CScannerIsInDistance`, `CScannerNewTargetNeeded`, `CScannerPawnSenses`, `CTaskCheckIsInFOV`, `CTaskCheckMovingFire`, `CTaskCheckTargetRange`, `CTaskCheckUnderFire` and 9 more | 64 |
| `MoveToStopped` | `MoveToFailed`, `MoveToFinished`, `MoveToStarted`, `MoveToStopped` | `MoveTo` | `CScannerDead`, `CScannerIsInDistance`, `CScannerNewTargetNeeded`, `CScannerPawnSenses`, `CTaskCheckIsInFOV`, `CTaskCheckMovingFire`, `CTaskCheckTargetRange`, `CTaskCheckUnderFire` and 9 more | 71 |
| `MoveToWithCombat` | `MoveToFailed`, `MoveToFinished`, `MoveToStarted` | - | `CScannerDead`, `CScannerIsInDistance`, `CScannerNewTargetNeeded`, `CScannerPawnSenses`, `CTaskCheckIsInFOV`, `CTaskCheckMovingFire`, `CTaskCheckTargetRange`, `CTaskCheckUnderFire` and 9 more | 64 |
| `PlayAnim` | `DominoAnimStarted`, `FinishedPlayAnim`, `InterruptedPlayAnim` | `PlayAnim`, `PlaySyncAnim` | `CTaskCleanBriefingAnim`, `CTaskPlayBriefingAnim` | 21 |
| `PlayBark` | `PlayBarkFinished`, `PlayBarkStarted` | `PlayBark` | `CTaskCheckIsPlayingBark`, `CTaskEmitBark`, `CTaskStopBark` | 13 |
| `ShootAtTarget` | `StartedShootAtTarget` | `ShootAtTarget` | `CScannerNewTargetNeeded`, `CTaskSetAimStrategy`, `CTaskSetLookStrategy`, `CTaskSetPawnAttribute`, `CTaskShoot`, `CTaskSwitchWeapon` | 13 |
| `SocialReactionDisable` | - | - | `CTaskSetAimStrategy`, `CTaskSetLookStrategy` | 4 |
| `SocialReactionEnable` | - | - | `CTaskSetAimStrategy`, `CTaskSetLookStrategy` | 4 |
| `SpecialCharacterCombat` | `StartedSpecialCombat` | `DoSpecialCharacterCombat` | `CTaskCleanBriefingAnim` | 3 |
| `StartSTP` | `STPFinished`, `STPStarted` | - | `CTaskActivateInfamyPose`, `CTaskBreakSocialPair`, `CTaskCheckViewBlocked`, `CTaskFindRandomDest`, `CTaskPathFind`, `CTaskPathFollow`, `CTaskResourceManager`, `CTaskSetAimStrategy` and 5 more | 43 |
| `StopSTP` | `STPFinished`, `STPStarted` | - | `CTaskActivateInfamyPose`, `CTaskBreakSocialPair`, `CTaskCheckViewBlocked`, `CTaskFindRandomDest`, `CTaskPathFind`, `CTaskPathFollow`, `CTaskResourceManager`, `CTaskSetAimStrategy` and 5 more | 43 |
| standing `CScannerDead1` | `MoveToFailed`, `MoveToFinished`, `MoveToStarted` | - | `CScannerDead`, `CScannerIsInDistance`, `CScannerNewTargetNeeded`, `CScannerPawnSenses`, `CTaskCheckIsInFOV`, `CTaskCheckMovingFire`, `CTaskCheckTargetRange`, `CTaskCheckUnderFire` and 9 more | 64 |
| standing `CheckFactBuddyDown` | `MoveToFailed`, `MoveToFinished`, `MoveToStarted` | - | `CScannerDead`, `CScannerFireProximity`, `CScannerInFOV`, `CScannerIsAIShootMeObjectValid`, `CScannerIsInDistance`, `CScannerIsUnderFire`, `CScannerNewTargetNeeded`, `CScannerPawnSenses` and 38 more | 1380 |
| standing `CheckFactResumeDefendLocation` | `MoveToFailed`, `MoveToFinished`, `MoveToStarted` | - | `CScannerDead`, `CScannerFireProximity`, `CScannerInFOV`, `CScannerIsAIShootMeObjectValid`, `CScannerIsInDistance`, `CScannerIsUnderFire`, `CScannerNewTargetNeeded`, `CScannerPawnSenses` and 38 more | 1379 |
| standing `CheckFactResumeMoveTo` | `MoveToFailed`, `MoveToFinished`, `MoveToStarted` | - | `CScannerDead`, `CScannerIsInDistance`, `CScannerNewTargetNeeded`, `CScannerPawnSenses`, `CTaskCheckIsInFOV`, `CTaskCheckMovingFire`, `CTaskCheckTargetRange`, `CTaskCheckUnderFire` and 9 more | 65 |
| standing `CheckIsPlayingAnim` | `DominoAnimStarted`, `FinishedPlayAnim`, `InterruptedPlayAnim` | - | `CTaskCleanBriefingAnim`, `CTaskPlayBriefingAnim` | 20 |
| standing `CheckProximities` | `CombatMercFound`, `EnterFOV`, `EnterRadiusBeckon`, `EnterRadiusBetrayal`, `EnterRadiusExit`, `EnterRadiusGreet`, `ExitFOV`, `ExitRadiusBeckon`, `ExitRadiusBetrayal`, `ExitRadiusExit`, `ExitRadiusGreet`, `InsideRadius`, `InsideRadiusBeckon`, `InsideRadiusBetrayal`, `InsideRadiusExit`, `InsideRadiusGreet`, `IsUnderAttack`, `NoCombatMercFound`, `OutsideRadius`, `OutsideRadiusBeckon`, `OutsideRadiusBetrayal`, `OutsideRadiusExit`, `OutsideRadiusGreet` | - | `CScannerFireProximity`, `CScannerIsInDistance`, `CScannerIsUnderFire`, `CScannerPawnSenses`, `CTaskCheckCombatMercInRadius`, `CTaskCheckIsInDistance`, `CTaskWatchFlyingProjectile` | 80 |
| standing `PlayAnim` | `DominoAnimStarted`, `FinishedPlayAnim`, `InterruptedPlayAnim` | - | `CTaskCleanBriefingAnim`, `CTaskPlayBriefingAnim` | 19 |
| standing `SendDominoEnded` | `DominoEnded` | - | - | 1 |
| standing `SendDominoEventMoveToFailed` | `MoveToFailed` | - | - | 2 |
| standing `SendDominoSpecialCombatStarted` | `StartedSpecialCombat` | - | - | 1 |
| standing `SetStartCombat` | `StartedSpecialCombat` | - | - | 2 |

## Actions: what a mission can do to the game

One row per node that acts on the engine. **Engine calls** are the bindings it calls, each a
`Lua_<Name>` function in `Dunia.dll`, and the component events it sends.

### Player weapons and inventory

| Node | What it does | Engine calls and component events | Graphs |
|---|---|---|---|
| `ManageInventory` | Edits the player's inventory: AddWeapon/AddGadget spawn an item and give it to the player, RefillAmmo refills weapon ammo, RefillSyrettes refills syrettes, and the Remove inputs strip all items, all weapons or all gadgets. Finished fires when the action is done; for the Add inputs that is after the item finishes spawning. | `AddGadget`, `AddWeapon`, `RefillSyrettes`, `RefillWeaponAmmo`, `RemoveAllGadget`, `RemoveAllInventory`, `RemoveAllWeapon`, `SpawnWeapon` | 7: a1bu00_tutorial, a1sm01_townescape, a2sm04_exileworld2 |
| `ManageWeapon` | Draw has the player draw a weapon (first selecting one from WeaponCategory if given); Holster puts it away. Both fire Finished right away. | `DrawWeapon`, `HolsterWeapon`, `SelectWeapon` | 31: a1bu00_tutorial, a1bu08_mountaincessna, a1gm00_grindelivery |
| `SetWeaponSafeMode` | Puts the player's weapon into safe mode (lowered, cannot fire) or back to normal by sending a command to the player entity, then fires Out. | `SetWeaponSafeMode` | 8: a1bu00_tutorial, a1sm03_defensereversal, a2lm09_dentalplan |
| `WeaponBazaar` | Unlocks an item for sale at the weapon shop (the bazaar), then fires Out. | `CWeaponBazaar:UnlockItem` | 1: convoymissions |
| `PickupState` | Makes a pickup collectable or not collectable by the player. | `CPickup_SetAsNotPickable`, `CPickup_SetAsPickable` | 4: a1gm00_grindelivery, a3sm15_buddiesbetrayalfinalbattle, assassination_missions |
| `SpawnMissionItem` | Spawns a pickup mission item of a given archetype on a pawn and fires Out, with the item, once the engine reports it spawned. | `SpawnPickupMissionItem` | none |
| `DLC1WeaponsSpawn` | DLC content: spawns a DLC1 weapon crate with a crossbow, silenced shotgun and sawed-off shotgun at one of ten hard-coded safehouse positions, chosen by the id of the entity that owns this script. Spawns nothing if the owner is not one of those ten; Out is declared but never fired. | `SpawnEntityFromArchetype` | 1: dlc1weapons |

### Player view, controls and HUD

| Node | What it does | Engine calls and component events | Graphs |
|---|---|---|---|
| `Set Camera` | Switches the view to a cinematic camera entity, or back to the normal player camera when no camera is given, then fires Out. | `SwitchCamera` | 1: a3sm15_buddiesbetrayalfinalbattle |
| `SetCameraLimits` | Limits how far the player can turn the camera left, right, up and down, by sending the four limits to the player entity, then fires Out. | `SetCameraLimits` | 3: a1sm01_townescape, a2sm04_exileworld2, openingsequence |
| `SetupPlayerForAnchorAnim` | Prepares the player entity to play an anchored animation (one tied to a fixed position in the world), optionally letting the player still move the camera, then fires Out. | `SetupPlayerForAnchorAnim` | 23: a1bu00_tutorial, a1lm01_copkiller, a1sm01_townescape |
| `SetActionMap` | Changes the player's input action map (which controls do what): In and Set replace it, Push stacks a new one on top, and Pop removes a named one. Every input fires Out. | `PopPlayerActionMap`, `PushPlayerActionMap`, `SetPlayerActionMap` | 18: a1bu00_tutorial, a1lm01_copkiller, a1lm06_oeduardrex |
| `SetHUDMode` | Switches the HUD between cinematic mode (for cutscene-like moments) and normal mode, then fires Out. | `SetCinematicUIMode` | 7: a1bu00_tutorial, a1sm01_townescape, a2sm08_warlordassassination |
| `PostFx` | Turns a named post-processing screen effect on or off, then fires Out. | `DisablePostFx`, `EnablePostFx` | 15: a1bu00_tutorial, a1sm01_townescape, a2sm04_exileworld2 |
| `CameraShakeAndRumble` | Plays a named camera shake plus gamepad rumble on the player, scaled by an intensity multiplier, then fires Out. | `CameraShakeAndGamePadRumble` | 7: a1lm03_junkyarddog, a1sm01_townescape, a2lm09_dentalplan |
| `Teleport Entity` | Teleports an entity to a destination entity's position and fires Out. Out fires even when an input is missing and nothing moved. | `TeleportEntity` | 11: a1bu00_tutorial, a1sm01_townescape, a2lm09_dentalplan |
| `SaveAfterTeleport` | Asks the player entity to save the game on its next update, meant for use right after teleporting the player so the save records the new position. | `CPlayerSoundAndFXComponent_SaveAtNextUpdate` | 1: fasttravel |
| `Objective Popup` | Pushes an objective notification onto the objective HUD, then fires Out. Nothing is shown if Type or Text is unset. | `CFCXObjectiveHudManager:PushNewObjective` | 8: a1sm01_townescape, common_customboxes, convoymissions |
| `ObjectiveState` | Sets the current objective state shown to the player, optionally with a popup, then fires Out. | `SetObjectiveState` | 84: a1bu00_tutorial, a1bu01_prison, a1bu02_arena |
| `GameElementObjective` | Changes the state of a map element (an objective marker shown on the map): enable, disable, or mark it as available. Each input sends the matching event to its map element component. | `CMapElementComponent_Available`, `CMapElementComponent_Disable`, `CMapElementComponent_Enable` | 28: a1bu01_prison, a1bu02_arena, a1bu03_dunkcage |
| `Override Map` | Replaces the texture of a named in-game map with another texture, then fires Out. | `OverrideMapTexture` | 1: a1bu00_tutorial |
| `TextToScreen` | Debug helper that draws text on screen for a while (arrays are joined), then fires Out immediately. Nothing is drawn if Text is unset. | `DrawTextToScreen` | 96: a1bu01_prison, a1bu02_arena, a1bu03_dunkcage |
| `PopUpConfirmationMessageBox` | Opens a yes/no confirmation box with localized title and text, and fires Yes or No depending on the player's choice. | `CGameMessageBoxHelper:CreateConfirmationMessageBox` | 3: assassination_missions, common_missionbriefings, fasttravel |
| `PopUpTutorialMessageBox` | Opens a modal tutorial message box with localized title, text and button label. Out fires once the player dismisses it. | `CGameMessageBoxHelper:CreateTutorialMessageBox` | 12: a1bu00_tutorial, a1gm00_grindelivery, a1sm01_townescape |
| `PopUpTutorialMessageBoxWithAMI` | Like PopUpTutorialMessageBox, but also passes an action map id, presumably so the text can show the key bound to an input action. Out fires once the player dismisses it. | `CGameMessageBoxHelper:CreateTutorialMessageBoxWithActionMap` | 3: a1bu00_tutorial, a1gm00_grindelivery, master_world1 |
| `CustomPopUpTutorialMessageBox` | Opens a tutorial message box using a specific UI page layout, with localized title, text and button label. Out fires once the player dismisses it. | `CGameMessageBoxHelper:CreateCustomTutorialMessageBox` | 2: a1gm00_grindelivery, convoymissions |
| `CustomPopUpTutorialMessageBoxWithAMI` | Like CustomPopUpTutorialMessageBox, but also passes an action map id, presumably so the text can show the key bound to an input action. Out fires once the player dismisses it. | `CGameMessageBoxHelper:CreateCustomTutorialMessageBoxWithActionMap` | 4: a1bu00_tutorial, master_world1 |
| `FloatingTutorialMessageBox` | Shows a small non-blocking tutorial hint with localized text. Hide removes it; Finished fires when it is hidden, either by Hide or when the engine dismisses it. | `CGameMessageBoxHelper:CreateFloatingTutorialMessageBox`, `CGameMessageBoxHelper:HideFloatingTutorialMessageBox` | 5: a1bu00_tutorial, a1sm01_townescape |
| `FloatingTutorialMessageBoxWithAMI` | Like FloatingTutorialMessageBox, but also passes an action map id, presumably so the hint can show the key bound to an input action. Finished fires when it is hidden. | `CGameMessageBoxHelper:CreateFloatingTutorialMessageBoxWithActionMap`, `CGameMessageBoxHelper:HideFloatingTutorialMessageBox` | 6: a1bu00_tutorial, a1gm00_grindelivery, master_world1 |
| `PopUpEndOfGame` | Asks the engine to show the end-of-game screen, then fires Out immediately. | `PopUpEndOfGame` | 1: a3sm15_buddiesbetrayalfinalbattle |
| `PopUpInGameCredits` | Asks the engine to show the in-game credits, then fires Out immediately. | `PopUpInGameCredits` | 1: openingsequence |
| `Tutorial` | Launches a tutorial of the given type and fires TutorialCompleted when the engine reports it is done. | `EnableTutorial` | 9: a1bu00_tutorial, a1gm00_grindelivery, master_world1 |

### Player health, malaria and death

| Node | What it does | Engine calls and component events | Graphs |
|---|---|---|---|
| `PlayerHeal` | Sends the player entity a 'healing done' event on its SP counters component, telling it a heal has finished, then fires Out. | `CFCXCountersComponentPlayerSP_HealingDone` | 3: a1bu00_tutorial, a1sm01_townescape, a2sm04_exileworld2 |
| `SetMalaria` | Controls the player's malaria: start or stop malaria 'bubble' mode, set how limited the pill supply is (limited, not-so-limited, unlimited), set the sickness level, end a blackout, or force a bubble blackout or a minor attack. Each input fires Out once it has acted. | `SetSicknessLevel`, `StopMalariaBlackout`, `CFCXCountersComponentPlayerSP_SetLimitedPills`, `CFCXCountersComponentPlayerSP_SetNotSoLimitedPills`, `CFCXCountersComponentPlayerSP_SetUnlimitedPills`, `CFCXCountersComponentPlayerSP_StartMalariaBubbleMode`, `CFCXCountersComponentPlayerSP_StopMalariaBubbleMode`, `CFCXCountersComponentPlayerSP_TriggerMalariaBubbleBlackout`, `CFCXCountersComponentPlayerSP_TriggerMinorMalariaAttack` | 11: a1bu00_tutorial, a1bu01_prison, a1bu02_arena |
| `Change Heal Preference` | Tells the engine whether the player's heal action should treat malaria before wounds (ChangeHealingPreference), then fires Out. | `ChangeHealingPreference` | 1: a1gm00_grindelivery |
| `SetScriptedDeathMode` | Turns scripted-death mode on or off, then fires Out. With it on, the player's death is presumably left to the mission script (see PlayerHealthEvents' ScriptedDeath) instead of the normal death handling. | `SetScriptedDeath` | 4: a1sm01_townescape, a1sm03_defensereversal, a2sm04_exileworld2 |
| `PlayerCanAccessMedicine` | Asks the engine whether the player can currently get malaria medicine and fires Yes or No. | `CanAccessMedicine` | 1: grin_missions |
| `PawnInvincibleState` | Makes a pawn invincible (SetInvincible) or vulnerable again (UnsetInvincible) by sending events to its counters component, then fires Out. | `CFCXCountersComponent_SetInvincible`, `CFCXCountersComponent_UnsetInvicible` | 10: a1sm01_townescape, a1sm03_defensereversal, a2sm06_hornetnest |
| `SendPierceStim` | Sends a pierce (bullet-type damage) stimulus to a target entity, optionally from an origin entity, then fires Out. | `SendPierceStimNoOrigin`, `SendPierceStimWithOrigin` | 5: a1sm03_defensereversal, a2sm04_exileworld2, a2sm08_warlordassassination |

### NPCs: animation, speech and orders

| Node | What it does | Engine calls and component events | Graphs |
|---|---|---|---|
| `PlayAnim` | Plays an animation on a pawn. Started fires when it begins, Finished fires when the animation is nearly over, and RealFinish fires when it has actually ended. | `PlayAnim` | 82: a1bu00_tutorial, a1bu01_prison, a1bu02_arena |
| `PlaySyncAnim` | Plays two paired animations on two pawns at the same time, with pawn A leading. Outputs track pawn A's animation: Started when it begins, Finished near its end, RealFinish when it has ended. | `ValidateSyncAnim`, `PlayAnim` | 8: a1bu00_tutorial, a2sm08_warlordassassination, a3sm13_housecleaning2 |
| `SimplePlayAnim` | Plays an animation on a simple object (not an AI pawn). Started and Finished fire when the object reports the animation starting and ending. | `PlayAnimSimpleObject` | 1: openingsequence |
| `Interrupt Anim` | Interrupts an animation started on a pawn by a Play Anim box and fires Interrupted when the pawn confirms. Fires Interrupted at once if no animation is tracked or the play command has not been sent yet. | `InterruptAnim` | 37: a1bu00_tutorial, a1bu01_prison, a1bu02_arena |
| `AnimationPackage` | Attaches or detaches a named animation package on an entity, which the engine applies through AttachAnimationPackage / DetachAnimationPackage. If the entity is not loaded yet, the box waits for it to spawn before acting. | `AttachAnimationPackage`, `DetachAnimationPackage` | 51: a1gm00_grindelivery, a1lm01_copkiller, a1lm02_reapsew |
| `PlayBark` | Makes a pawn speak a bark (a short spoken line) picked by mission and block name. Started and Finished fire as the line begins and ends, and the player is notified that someone talked each time. | `SendSomeoneTalkedEventToPlayer`, `PlayBark` | 49: a1bu00_tutorial, a1bu01_prison, a1bu02_arena |
| `InterruptBark` | Interrupts a bark (short spoken line) started on a pawn by a PlayBark box and fires Interrupted when the pawn confirms. Fires Interrupted at once if no bark is tracked or the bark command has not been sent yet. | `InterruptBark` | 22: a1bu01_prison, a1bu02_arena, a1bu03_dunkcage |
| `PlayEmotion` | Sets a pawn's emotion, picked by which input fires (Afraid, Angry, Bored, Happy and so on), via the engine's PlayEmotion call, then fires Out. | `PlayEmotion` | 2: a2sm06_hornetnest, common_hq_doorman |
| `LookatTarget` | Makes a pawn look at a target entity (Start), waiting for the pawn to load first, or stops it looking (Stop). Out fires after either; Start fires Out at once if an input is missing. | `LookAtTarget`, `StopLookatTarget` | 33: a1bu00_tutorial, a1bu01_prison, a1bu02_arena |
| `SetLookAtTargets` | Assigns a pawn's look-at targets for four roles (player, boss, helper, guard), waiting for the pawn to load first, then fires Out. | `SetLookAtTargetID` | 24: a1bu00_tutorial, a1bu08_mountaincessna, a1gm00_grindelivery |
| `MoveTo` | Orders a pawn to move to a destination entity (Start) or stop moving (Stop). Started, Finished, Failed and Stopped fire as the pawn reports each event. | `MoveTo`, `MoveToStopped` | 9: a2lm09_dentalplan, a2lm10_flyingjackal, a2lm11_abridgetoofar |
| `FollowPath` | Makes a pawn follow a path entity (Start) or stop (Stop). Out fires immediately; Finished fires when the pawn reports the path is complete. | `FollowPathStart`, `FollowPathStop` | 4: a1bu00_tutorial, a2lm09_dentalplan, a3sm14_heartofdarkeness |
| `DefendLocation` | Orders a pawn to defend a location within a radius (Start) or to stop (Stop). Start waits for the location entity to load; Stopped fires once the pawn confirms it has stopped. | `DefendLocation` | 2: a3sm15_buddiesbetrayalfinalbattle, common_customboxes |
| `ShootAtTarget` | Orders a pawn to shoot at a target entity, waiting for the target to load first. Started fires when the pawn reports it has begun shooting. | `ShootAtTarget` | 2: a1sm03_defensereversal, a2sm06_hornetnest |
| `DoSpecialCharacterCombat` | Sends a special-character pawn into its special combat behaviour and fires Out when the pawn reports that it has started. | `SpecialCharacterCombat` | 30: a1lm01_copkiller, a1lm02_reapsew, a1lm04_directspear |
| `UseSTP` | Tells a pawn to start (Start) or stop (Stop, Abort) using an STP, an engine behaviour the script does not explain. Started and Stopped fire as the pawn reports each. | `UseSTP` | 12: a1bu01_prison, a1bu02_arena, a1bu03_dunkcage |
| `StopDominoBrain` | Tells a pawn to end its Domino-scripted behaviour, handing it back to its normal AI, and fires Out when the pawn reports it has ended. | `DominoEnd` | 17: a1bu00_tutorial, a1lm01_copkiller, a1lm06_oeduardrex |
| `Add ScriptedSceneParticipant` | Registers an object as a participant of a scripted scene (Add) or unregisters it (Remove). Add waits until both entities are loaded before registering, so Out may fire later. | `AddScriptedSceneParticipant`, `RemoveScriptedSceneParticipant` | 36: a1bu00_tutorial, a1gm00_grindelivery, a1lm01_copkiller |
| `ScriptedScenePrefab` | Starts or stops a scripted scene (a prefab-driven staged scene), optionally adding up to two extra participants. Start waits until the scene and all given participants are loaded before starting. | `AddScriptedSceneParticipant`, `CScriptedScenePrefabEntity_StartScriptedScene`, `CScriptedScenePrefabEntity_StopScriptedScene` | 54: a1bu00_tutorial, a1bu08_mountaincessna, a1gm00_grindelivery |
| `Attach Anchor` | Anchors a pawn to an object entity by calling the engine's AttachAnchor, waiting first until both are loaded. Out fires once attached, or at once if either input is missing. | `AttachAnchor` | 4: a1sm03_defensereversal, common_customboxes, common_missionbriefings |
| `PawnInteraction` | While enabled, makes a pawn usable by the player and fires PlayerInteracted each time the player uses it. Disable makes the pawn unusable again. | `SetUsability` | 27: a1bu08_mountaincessna, a1gm00_grindelivery, a1lm06_oeduardrex |
| `PawnInteractiveState` | Makes a pawn usable (Enable) or unusable (Disable) by the player without listening for the use itself, then fires Out. | `SetUsability` | 7: a3sm13_housecleaning2, common_hq_doorman, common_missionbriefings |

### NPCs: groups, reinforcements and AI modes

| Node | What it does | Engine calls and component events | Graphs |
|---|---|---|---|
| `Spawn Reinforcement` | Starts a reinforcement scenario from a reinforcement point towards a target, waiting until both entities are loaded, then fires Out. | `SpawnReinforcementScenario` | 9: a1lm02_reapsew, a1lm06_oeduardrex, a1sm02_foolserrand |
| `ReinforcementRegion` | Changes how a game region spawns mercenary reinforcements by passing a density and threshold to the engine, then fires Out. | `ChangeReinforcementRegionSpawnRate` | 4: a1sm01_townescape, a1sm03_defensereversal, a2sm06_hornetnest |
| `SocialRegion` | Enables or disables a social region (an area that groups AI into a shared idle/combat state). | `CSocialRegion_Disable`, `CSocialRegion_Enable` | 9: a1sm01_townescape, a1sm03_defensereversal, a2lm09_dentalplan |
| `ForceSocialRegionToCombat` | Asks the engine to force a social region into combat state via ForceSocialRegionToCombat(). | `ForceSocialRegionToCombat` | 5: a3sm12_housecleaning1, bsq21_wipethecompetition, common_hq_doorman |
| `SendSocialEventToPawn` | Sends a social event command to a pawn and fires Out straight away. What the pawn does with it is up to the engine. | `SendSocialEventToPawn` | none |
| `ScriptedAIMode` | Switches the global scripted AI mode on or off, via EnableScriptedAIMode/DisableScriptedAIMode. What the mode changes in AI behaviour is not visible from the script. | `DisableScriptedAIMode`, `EnableScriptedAIMode` | 1: openingsequence |
| `NavmeshDeadZone` | Turns a navmesh dead-zone volume on or off; while on, AI pathfinding treats that area as blocked. | `CAIToggleNavmeshComponent_DisableNavMeshVolume`, `CAIToggleNavmeshComponent_EnableNavMeshVolume` | 1: a2lm08_pipedreams |
| `StimsEmitter` | Turns a stims emitter on or off. A stims emitter is a component that sends stimuli (such as sounds or alerts) that AI can perceive. | `CStimsEmitterComponent_Disable`, `CStimsEmitterComponent_Enable` | 5: a2lm10_flyingjackal, a2lm11_abridgetoofar, a2sm08_warlordassassination |
| `KillBuddy` | Kills a buddy outright through the engine's KillPawnAgent call and fires Out. Despite its input's name, the script sends no stimulus itself. | `KillPawnAgent` | 1: common_customboxes |

### Buddies in the world

| Node | What it does | Engine calls and component events | Graphs |
|---|---|---|---|
| `SpawnBuddy` | Spawns a named buddy at a spawn point through the buddies manager. Out fires once the buddy is positioned; BuddyReady fires once it has also fully spawned. Nothing fires if the buddy cannot be spawned. | `CBuddiesManager:PositionSpawnedBuddy`, `CBuddiesManager:SpawnBuddy` | 11: a1gm00_grindelivery, a1sm03_defensereversal, a2sm06_hornetnest |
| `SpawnPrimaryBuddy` | Spawns the player's current primary buddy at a spawn point. Out fires once the buddy is positioned, or at once with an empty SpawnedBuddy if no primary buddy is available; BuddyReady fires once it has fully spawned. | `CBuddiesManager:PositionSpawnedBuddy`, `CBuddiesManager:SpawnPrimaryBuddy` | 16: a1lm01_copkiller, a1lm02_reapsew, a1lm03_junkyarddog |
| `RemoveBuddy` | Removes a buddy from the world through the buddies manager and fires Out. | `CBuddiesManager:RemoveBuddyFromWorld` | 36: a1bu01_prison, a1bu02_arena, a1bu03_dunkcage |
| `AssignBuddy` | Activates a buddy mission and spawns the buddy assigned to it at a spawn point. Out fires once the buddy is positioned; BuddyReady fires once it is also fully spawned. | `CBuddiesManager:AssignBuddy`, `CBuddiesManager:PositionSpawnedBuddy`, `CFCXMissionManager:ActivateBuddyMission` | 9: a1bu01_prison, a1bu02_arena, a1bu03_dunkcage |
| `SetBuddyDown` | Turns the buddy-down state on or off for a buddy (being downed and needing rescue instead of dying), and separately turns its 'buddy down success' on or off, by sending events to its AI component. Fires Out after each. | `CFCXAIComponent_DisableBuddyDown`, `CFCXAIComponent_DisableBuddyDownSuccess`, `CFCXAIComponent_EnableBuddyDown`, `CFCXAIComponent_EnableBuddyDownSuccess` | 3: a1bu08_mountaincessna, a2bu05_blackmamba, a2lm11_abridgetoofar |
| `SetBuddyHealth` | Sets up a buddy's maximum health through the engine's SetupBuddyHealth call, then fires Out. | `SetupBuddyHealth` | 1: a1sm03_defensereversal |

### Vehicles and animals

| Node | What it does | Engine calls and component events | Graphs |
|---|---|---|---|
| `VehicleFollowPath` | Puts one or two pawns into a vehicle (GetIn), then drives the vehicle along a path (Start) or stops it (Stop). InVehicle fires after GetIn; Out fires after Start or Stop; Finished fires when the path is complete. | `SetupVehicleFollowPath`, `StartVehicleFollowPath`, `StopVehicleFollowPath` | 1: openingsequence |
| `VehicleRide` | Places a character into a vehicle seat as a passenger, or takes them out again. It waits for both the vehicle and the character to spawn first. | `BindToVehicleRide`, `UnbindFromVehicleRide` | 1: openingsequence |
| `VehicleState` | Changes a vehicle's state: usable or not usable by the player, destructible or indestructible, or engine broken. | `CVehicle_SetAsDestructable`, `CVehicle_SetAsIndestructable`, `CVehicle_SetAsUnusable`, `CVehicle_SetAsUsable`, `CVehicle_SetEngineBroken` | 3: a1bu00_tutorial, a1lm04_directspear, a2lm09_dentalplan |
| `ConvoyMission` | Starts a convoy mission on a convoy entity and waits for its result: Success fires when the convoy reports success, Failure when it reports failure. Cancel tells a running convoy to call itself off. | `CancelConvoy`, `StartConvoy` | 4: a1lm01_copkiller, assassination_missions, bsq15_brewery |
| `AnimalFollowPath` | Makes an animal walk along a path entity (Start) or stops it (Stop). Out fires immediately; Finished fires when the engine reports the path is complete. | `StartAnimalFollowPath`, `StopAnimalFollowPath` | 1: openingsequence |

### World, environment and set pieces

| Node | What it does | Engine calls and component events | Graphs |
|---|---|---|---|
| `SetTimeOfDay` | Sets the in-game clock to a given hour and minute, or advances it by that many hours and minutes, wrapping past midnight. | `CDynamicEnvironmentManager:GetScriptedTimeOfDay`, `CDynamicEnvironmentManager:SetScriptedTimeOfDay` | 4: a1bu00_tutorial, a1sm01_townescape, fasttravel |
| `GetTimeOfDay` | Reads the current in-game time of day and outputs it as hour and minute. | `CDynamicEnvironmentManager:GetScriptedTimeOfDay` | none |
| `OverrideEnvironmentAdaptiveBloom` | Overrides the environment's adaptive bloom (automatic glow/exposure) with a named setting, blending in over a transition time, or removes that override. | `CDynamicEnvironmentManager:RemoveAdaptiveBloomOverride`, `CDynamicEnvironmentManager:SetAdaptiveBloomOverride` | 1: a1sm01_townescape |
| `OverrideEnvironmentCloud` | Overrides the sky's cloud setting with a named preset, blending in over a transition time, or removes that override. | `CDynamicEnvironmentManager:RemoveCloudOverride`, `CDynamicEnvironmentManager:SetCloudOverride` | 1: common_customboxes |
| `OverrideEnvironmentDepthOfField` | Overrides the depth-of-field (distance blur) setting with a named preset, blending in over a transition time, or removes that override. | `CDynamicEnvironmentManager:RemoveDepthOfFieldOverride`, `CDynamicEnvironmentManager:SetDepthOfFieldOverride` | 1: a1sm01_townescape |
| `OverrideEnvironmentFog` | Overrides the environment fog with a named preset, blending in over a transition time, or removes that override. | `CDynamicEnvironmentManager:RemoveFogOverride`, `CDynamicEnvironmentManager:SetFogOverride` | 4: a1lm05_growop, a1sm01_townescape, a2sm06_hornetnest |
| `OverrideEnvironmentLighting` | Overrides the environment lighting with a named preset, blending in over a transition time, or removes that override. | `CDynamicEnvironmentManager:RemoveLightingOverride`, `CDynamicEnvironmentManager:SetLightingOverride` | 1: a1sm01_townescape |
| `OverrideEnvironmentStormFactor` | Forces the weather's storm intensity to a given factor, blending in over a transition time, or hands storm control back to the normal weather system. | `CDynamicEnvironmentManager:RemoveScriptedStormFactorOverride`, `CDynamicEnvironmentManager:SetScriptedStormFactorOverride` | 1: a3sm15_buddiesbetrayalfinalbattle |
| `OverrideEnvironmentWind` | Overrides the wind with a named preset, blending in over a transition time, or removes that override. | `CDynamicEnvironmentManager:RemoveWindOverride`, `CDynamicEnvironmentManager:SetWindOverride` | 1: common_customboxes |
| `DesertStorm` | Asks the engine to start or stop a desert storm effect, optionally aimed at a destination entity, then fires Out. | `StartDesertStorm`, `StopDesertStorm` | 1: a2sm04_exileworld2 |
| `DesertOverrideSetting` | Adds or removes an override that forces a world sector to count as low desert and/or high desert, then fires Out. The override is keyed by world and sector; what 'desert' drives in game is not visible in the script. | `AddOverrideDesertSetting`, `RemoveOverrideDesertSetting` | 1: a2sm05_reprisal1 |
| `StartDefoliantFX` | Starts the defoliant visual effect at up to six entities with a given radius, then fires Out. It uses the longest run of set entities starting at Entity1. | `StartDefoliantFX` | 1: a1lm05_growop |
| `SetWaterLevel` | Sets the water surface height in one sector of a world, via the Domino water level manager. | `CDominoWaterLevelManager:SetWaterLevel` | 1: a2lm08_pipedreams |
| `Change Map Army` | Asks the gameplay manager to change which army (colour) a named location shows as on the map, via SetMapArmy. Out always fires, even when an input is missing and nothing is changed. | `CFCXGameplayManager:SetMapArmy` | 2: a2sm05_reprisal1 |
| `ChangeWorld` | Moves the player to another world (for example the second map), at a given spawn point or at the world's default spawn point, and prints a 'Switching to world' debug message on screen. | `DrawTextToScreen`, `GameChangeWorld`, `GameChangeWorldDefaultSpawnPoint` | 3: grin_missions, master_world1, master_world2 |
| `Radio` | Turns the in-world radio broadcasts on or off, via the engine's EnableRadioBroadcast call. | `EnableRadioBroadcast` | 1: a2lm07_radioarmageddon |
| `TownEscape` | Starts or stops the 'town escape' sequence through the engine calls StartTownEscape/StopTownEscape, then fires Out. | `StartTownEscape`, `StopTownEscape` | 2: a1sm01_townescape, a2sm06_hornetnest |
| `BargeAssault` | Controls the scripted barge-assault sequence: Start begins it on a barge entity, Stop ends it, Breakdown and Repaired tell the engine the barge broke down or was fixed, and EnableZone/DisableZone switch numbered zones of the assault on or off. Each input just forwards to an engine call; the box has no outputs. | `BargeBreakdown`, `BargeDisableZone`, `BargeEnableZone`, `BargeRepaired`, `StartBargeAssault`, `StopBargeAssault` | 1: a2sm06_hornetnest |
| `DentalPlan` | Starts or stops the combat sequence of the 'Dental Plan' mission through the engine calls StartDentalPlan/StopDentalPlan, then fires Out. | `StartDentalPlan`, `StopDentalPlan` | 1: a2lm09_dentalplan |
| `JacksBuddy` | Starts or stops the combat sequence of the 'Jack's Buddy' mission through the engine calls StartJacksBuddy/StopJacksBuddy, then fires Out. | `StartJacksBuddy`, `StopJacksBuddy` | 1: a2sm07_jacksbuddy |
| `DefenceReversal` | Controls the 'defence reversal' scripted attack: StartAttack launches it at a given attack level (optionally at Mike's place, marking the betrayed buddies), StopAttack ends it, and SetupBuddiesForMikes places a primary buddy for the Mike's place version. Each fires Out when it acts. | `SetupDefenceRevesalMikesPlace`, `StartDefenceReversal`, `StopDefenceReversal`, `CBuddiesManager:SetDefenceRevesalBetrayedBuddies` | 3: a1sm03_defensereversal |
| `BuddyBetrayal` | Asks the engine to start the buddy-betrayal sequence (StartBuddyBetrayal), setting up the army for the scene where a buddy betrays the player, then fires Out. | `StartBuddyBetrayal` | 1: a3sm15_buddiesbetrayalfinalbattle |

### Entities, triggers and objects

| Node | What it does | Engine calls and component events | Graphs |
|---|---|---|---|
| `RemoveEntity` | Removes an entity from the world. Out always fires, even if Entity is unset. | `RemoveEntity` | 4: a1sm01_townescape, a3sm14_heartofdarkeness, common_hq_doorman |
| `Remove Entities In Trigger` | Deletes every entity currently inside a proximity trigger volume, via DeleteEntityInTrigger. Out always fires. | `DeleteEntityInTrigger` | none |
| `SetVisibilty` | Shows or hides an entity. | `SetVisibility` | 19: a1lm01_copkiller, a1sm02_foolserrand, a2lm08_pipedreams |
| `Bind` | Attaches EntityA to EntityB (optionally to one of B's bones) so it moves with it, or undoes that attachment. The work is done by the engine's Bind/UnBind calls. | `Bind`, `UnBind` | 1: a3sm15_buddiesbetrayalfinalbattle |
| `SetScriptedCollisionGroup` | Moves an entity into the 'scripted' collision group, via SetToScriptedCollisionGroup, waiting for it to spawn if it is not loaded yet. What that group collides with is not visible from the script. | `SetToScriptedCollisionGroup` | 1: a3sm14_heartofdarkeness |
| `SendChangeStateEvent` | Moves a compound physics object (a multi-state destructible) to its next state, or forces it into a specific state. ForceState waits for the entity to spawn if needed. | `SendForceState`, `CCompoundPhysComponent_ChangeState` | 29: a1bu00_tutorial, a1lm02_reapsew, a1lm04_directspear |
| `CompoundDestructibility` | Makes a compound physics object (a destructible built from parts) able or unable to take damage. | `CCompoundPhysComponent_SetAsDamageable`, `CCompoundPhysComponent_SetAsNotDamageable` | 1: a1sm03_defensereversal |
| `ParticleSystem` | Controls a placed particle effect: start (play), pause, stop, or clean (presumably clearing particles already emitted). | `CNewParticlesComponent_CleanParticles`, `CNewParticlesComponent_PauseParticles`, `CNewParticlesComponent_PlayParticles`, `CNewParticlesComponent_StopParticles` | 17: a1lm02_reapsew, a1lm03_junkyarddog, a1sm01_townescape |
| `TriggerState` | Enables or disables a trigger, or makes a proximity trigger usable or not usable by the player. SetAsUsable can also set whether use requires looking at the trigger or facing it within an angle. | `CBaseTriggerComponent_SetDisabled`, `CBaseTriggerComponent_SetEnabled`, `CProximityTriggerComponent_SetAsUnusable`, `CProximityTriggerComponent_SetAsUsable`, `CProximityTriggerComponent_SetCheckAngle`, `CProximityTriggerComponent_SetCheckLookAt`, `CProximityTriggerComponent_SetNotCheckAngle`, `CProximityTriggerComponent_SetNotCheckLookAt` | 28: a1bu00_tutorial, a1gm00_grindelivery, a1lm01_copkiller |
| `Trigger Pusher` | Tells a pusher entity to push obstacles out of its way (engine event CPusher_PushObstalceAway). | `CPusher_PushObstalceAway` | 3: a1bu00_tutorial, a2lm09_dentalplan, a3sm15_buddiesbetrayalfinalbattle |
| `Door` | Locks or unlocks a door for use, and optionally listens for it being pushed or pulled open. | `CDoor_Disable`, `CDoor_Enable` | 35: a1bu00_tutorial, a1bu01_prison, a1bu02_arena |
| `UsableEntity` | Makes an entity usable or not usable by the player, sets the size of its use area, and optionally listens for the player using it. | `SetUsableEntitySize`, `CUsableComponent_Disable`, `CUsableComponent_Enable` | none |
| `Bedroll` | Enables or disables a bedroll (the sleep/save point) so the player can or cannot use it. | `CBedroll_SetDisabled`, `CBedroll_SetEnabled` | none |
| `Get Entity in Prefab` | Looks up an object by name inside a placed prefab and outputs it as an entity. If the prefab is not loaded yet, it waits for it to spawn first. | `GetEntityInPrefab` | 30: a1bu00_tutorial, a1lm01_copkiller, a1sm01_townescape |
| `Get Closest Automatic Prefab` | Finds the automatic prefab closest to a pawn, waiting for the pawn to load if needed, then fires Out. Prefab is empty if none is found or no pawn is given. | `GetClosestAutomaticPrefab` | 2: common_missionbriefings, savepoints |

### Sound, music and cinematics

| Node | What it does | Engine calls and component events | Graphs |
|---|---|---|---|
| `PlaySound` | Plays a sound on an entity. If the entity is not loaded yet, it waits until it spawns. Started fires when playback begins and Finished when it ends; nothing happens if any input is unset. | `CDominoSoundManager:PlaySound` | 27: a1lm02_reapsew, a1lm03_junkyarddog, a1lm04_directspear |
| `PlayMusic` | Asks the music manager to play a music cue, optionally fading out the current music first and tied to an entity, then fires Out. Nothing plays if SoundId or SoundType is unset, but Out still fires. | `CMusicManager:PlayMusicFromLua` | 21: a1sm01_townescape, a1sm02_foolserrand, a1sm03_defensereversal |
| `SetMusicState` | Tells the music manager which world's music set to use, then fires Out. | `CMusicManager:SetWorld` | 56: a1lm01_copkiller, a1lm02_reapsew, a1lm03_junkyarddog |
| `SoundMixing` | Starts or stops a sound-mixing preset (the engine's mix override, such as ducking some sound groups), then fires Out. | `StartSoundMixingFromLua`, `StopSoundMixingFromLua` | 11: a1sm01_townescape, a1sm03_defensereversal, a2sm04_exileworld2 |
| `SetMissionBarkBankState` | Loads or unloads a mission's bark bank (the set of short NPC voice lines for that mission). Optionally reports when the bank has finished loading for a given character. | `CFCXBarkManagerService:LoadMissionBarkBank`, `CFCXBarkManagerService:RegisterMissionBankLoadedCallback`, `CFCXBarkManagerService:UnloadMissionBarkBank`, `CFCXBarkManagerService:UnregisterMissionBankLoadedCallback` | 111: a1bu00_tutorial, a1bu01_prison, a1bu02_arena |
| `Load AMBX Script` | Starts or stops a named amBX script (the Philips amBX ambient light/fan/rumble peripheral), then fires Out. | `GameStartStopAMBXScript` | 2: a3sm15_buddiesbetrayalfinalbattle |
| `Sequence` | Plays, stops, pauses or resumes a named cinematic (movie system) sequence. | `CMovieSystem:CommandSequence` | 11: a1lm05_growop, a1sm01_townescape, a1sm03_defensereversal |
| `UnloadMovieSequence` | Unloads a cinematic sequence from the movie system and registers it with the mission manager as a sequence to unload. | `CFCXMissionManager:AddMovieSequenceToUnload`, `CMovieSystem:CommandSequence` | 1: openingsequence |

### Nodes that only wait, keep records or route

- **Only wait:** the nodes in the waits tables above that do nothing else: `AreaScoutingEvents`,
  `BuddyHealthEvents`, `BuddyWager`, `CheckCombatMercsInRadius`, `CheckIsUnderAttack`,
  `CheckPlayerInFOV`, `CheckProximityRadius`, `CheckSocialRegionStatus`, `CompoundObject`,
  `ConsoleCommand`, `DefenceReversalLastBuddyEvent`, `Delay`, `DesertListener`,
  `DetectSocialEngagement`, `Entity Removed`, `EvaluateProximityRadius`, `HealthEvents`,
  `Input Listener`, `LookAtTrigger`, `MessageListener`, `PhoneCall`, `PickupListener`,
  `PickupMissionItem`, `PlayerHealthEvents`, `PlayerMalariaEvents`, `ProximityTrigger`,
  `RescueBuddyEvent`, `SequenceTimer`, `StartScript`, `Status Listener`, `StopScript`,
  `VehicleDamage`, `VehicleListener`.
- **Keep records or plumb the scripts:** 46 nodes read or set only the campaign's records (missions,
  buddies, tapes, rewards, factions) or the scripts' own plumbing (messages, closing a script, the
  player's id). A change to the campaign or the save reaches them, not one to how the world plays:
  `AcceptedMissionCount`, `AchievementData`, `AddHistoryPointsToPrimaryBuddy`, `BroadcastMessage`,
  `BuddyAvailability`, `BuddyDied`, `BuddyRescue`, `BuddyRescueState`, `BuddyState`, the five
  `BYPASS_` nodes and `CHEAT_SetRescueBuddy`, `CheckAutorunEnabled`, `CloseScript`,
  `CurrentGreetingHeard`, `GetBetrayedBuddyList`, `GetBuddyList`, `GetCurrentGreeting`,
  `Get Entity Name`, `Get Local Player`, `Get Malaria Pill Count`, `GetMissionState`,
  `GetPrimaryBuddyName`, `GiveMissionReward`, `HeardBriefing`, `IsPartnerMissionUnlocked`,
  `JackalTapes`, `MissionCompleted`, `MissionFaction`, `MissionSubverted`, `PartnerTapes`,
  `RescueBuddyInMenu`, `SafeHouseStatus`, `SelectMission`, `Send PlayGame`, `SetBuddySavePointMode`,
  `SetCurrentMission`, `SetLibraryMissionState`, `SetMissionState`, `SetSidequestMissionState`,
  `SubvertedMissionCount`, `WasBetrayed`, `WinningFaction`.
- **Route only:** 30 nodes never reach the engine: the compare, set, arithmetic, random and logging
  nodes, `ForEach`, `Index List`, `Multiple AND`, `Once Only`, `Output Order`, `RemoveCallbacks`,
  `Simple Node`, `Switch` and `Test if nil`.

## State a script leaves set

What a node sets stays set after it fires, until another node undoes it. A mod that assumes the
default state meets these in a mission.

| State | Set by (graphs) | What a mod meets |
|---|---|---|
| the player's action map pushed or replaced | `SetActionMap` (18) | a control the mod adds, missing from the pushed map |
| the weapon in safe mode: lowered, cannot fire | `SetWeaponSafeMode` (8) | a mod that raises, aims or fires the gun itself |
| the camera on a cinematic camera, its turn limited, or the player anchored to an animation | `Set Camera` (1), `SetCameraLimits` (3), `SetupPlayerForAnchorAnim` (23) | a camera or body mod: third person, lean, sway, the player's legs |
| the HUD in cinematic mode, a post effect on | `SetHUDMode` (7), `PostFx` (15) | a HUD or screen effect the mod draws |
| scripted death, a pawn invincible | `SetScriptedDeathMode` (4), `PawnInvincibleState` (10) | a damage or death mod |
| the inventory stripped or given | `ManageInventory` (7), `ManageWeapon` (31) | an inventory mod's own slots |
| scripted time of day and environment overrides: fog, cloud, wind, lighting, bloom, depth of field, storm, desert, defoliant | `SetTimeOfDay` (4), the seven `OverrideEnvironment` nodes (1 to 4), `DesertStorm`, `DesertOverrideSetting`, `StartDefoliantFX` (1 each) | a sky, weather or grading mod |
| a sound mix and the music's state | `SoundMixing` (11), `SetMusicState` (56) | a sound mod's own mix or music |
| scripted AI mode, navmesh volumes, social regions, reinforcement rate, stims | `ScriptedAIMode` (1), `NavmeshDeadZone` (1), `SocialRegion` (9), `ReinforcementRegion` (4), `StimsEmitter` (5) | an AI mod |
| a vehicle unusable, indestructible or with its engine broken | `VehicleState` (3) | a vehicle mod |
| pickups, doors, triggers and usable objects switched off or on | `PickupState` (4), `Door` (35), `TriggerState` (28), `UsableEntity` and `Bedroll` (0) | a mod that uses or hides them |
| malaria's pill and attack mode | `SetMalaria` (11) | a malaria or healing mod |
| the map's texture replaced | `Override Map` (1) | a map mod |
| the water level | `SetWaterLevel` (1) | a water mod |

## World objects a mission names

A graph names placed objects by entity id in its data: `self.Brother = "2053566035455383012"`, or a
box's pin set straight to an id, as `ConvoyMission`'s `ConvoyEntity`. The played graphs name 1,856
objects in 211 graphs. 1,618 are placed in the world files: 1,249 in sectors, 367 in the two worlds'
`mapsdata` (convoys and other map entities), 2 in landmark files. The other 238 are in no extracted
world file and come into being at run time.

| Most named through | Uses |
|---|---|
| `SetEntity` (a graph variable, then any node) | 512 |
| `ProximityTrigger.Trigger` | 218 |
| `PlaySound` | 186 |
| `ParticleSystem` | 109 |
| `Door` | 101 |
| `SpawnReinforcement` | 83 |
| `ScriptedScenePrefab` | 75 |
| `AnimationPackage` | 69 |

A layer that moves, removes, renames or rebuilds one of these objects leaves the node acting on
nothing or waiting for it forever. 682 of them are characters, each placed from an archetype
(`tplCreatureType`, `buddies.MissionSpecific.Chiefs_Brother` for the Brother), so a change to that
archetype reaches the mission too. The table of every id, with its level and sector or file, name,
class, archetype, position, the graphs naming it and the node pins it feeds, is
`tmp/derived/domino-nodes/named_entities.tsv` in the project.

## Quirks in the shipped scripts

- `CheckProximityRadius` waits for `OutsideRadiusBetrayaln`, while the brains send
  `OutsideRadiusBetrayal`, so that output never fires.
- No sender exists for `BuddyDown_Start` and `BuddyDown_Died` (`BuddyHealthEvents`, 6 graphs), nor for
  `SocialEngagementDetected` and `SocialEngagementAborted` (`DetectSocialEngagement`, which no played
  graph uses).
- 21 nodes are used by no played graph.
- `DLC1WeaponsSpawn` declares a delayed `Out` it never fires.
