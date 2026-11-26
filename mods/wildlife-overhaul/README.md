# Wildlife Overhaul

More varied and more dangerous wildlife, toward [attacking animals](../../docs/docs/design/attacking-animals.md):
new behaviours first, then new animals alongside the old ones. An FCSE plugin plus a data layer: a
`layer/` you install with `jackall-cli mod build`, which carries the plugin once `build.ps1` has
staged it.

| Animal | Behaviour | Status |
|---|---|---|
| Cape buffalo | charges the player instead of fleeing, gores on contact, then runs off | charge seen in game |
| | a gore knocks the player down; they get up, unless it was the killing blow | built, not seen in game |
| Hyena (new) | Far Cry 3's cut spotted hyena from an Xbox 360 prototype, on its own rig and clips, six packs of three in each world | seen with fc2drive |
| | stalks the player from 60 m, bites and backs off, one at a time while the rest of the pack keeps 12 m off | seen with fc2drive on the test range |
| Fish (new) | shoals of Far Cry 3's river fish under water in lakes and rivers, day and night | seen with fc2drive |
| Snake (new) | Far Cry 3's snake by rocks in the wild: rears and hisses at 6 m, strikes at arm's length | seen with fc2drive |
| Ostrich (new) | Far Cry 3's cassowary in threes beside herds: flees, and kicks the player down at 2.5 m | seen with fc2drive on the test range |
| Lion (new) | a lioness on Far Cry 3's tiger, its stripes painted out, in prides of three: stalks from 50 m and pounces, knocking the player down | seen with fc2drive on the test range |
| Crocodile (new) | Far Cry 3's crocodile on banks: hisses at 8 m and lunges at 3 m, knocking the player down | seen with fc2drive, a placed one in world 1 |
| Leopard (new) | Far Cry 3's leopard alone on rock outcrops: slinks off from 30 m, pounces on a player who gets within 4 m | seen with fc2drive on the test range |
| Bushpig (new) | Far Cry 3's boar in sounders of three by water: flees, butts a player who corners it within 3 m | seen with fc2drive on the test range |
| Village dog (new) | Far Cry 3's pitbull in Pala and Mosate Selao: barks at a stranger and follows at 7 m, lunges barking without biting | seen with fc2drive on the test range |
| Baboon (new) | Far Cry 3's macaque in troops of six at rock outcrops: one male at a time bluff-charges, biting only a player within 2 m | seen with fc2drive on the test range |
| Tortoise, crab (new) | Far Cry 3's giant tortoise alone in the open, pulling into its shell when you come close; its crab in threes at the water's edge | seen with fc2drive on the test range |
| Birds, vultures (new) | Far Cry 3's crows over settlements, black eagles over the hills, vultures circling the open country and at kills, where three eat on the ground | seen with fc2drive; a placed kill in world 1 |

## The buffalo charge

`Animals.Quadrupeds.CapeBuffalo` gets its own brain, `wildlifeoverhaul_buffalo.ai.rml`: retail's
`animalbrain.ai.rml` renamed to `::WildlifeBuffalo/`, with one change to the alert plan. When the
buffalo is alarmed - shot at, hit, hearing gunfire or seeing the player within 25 m - and the player
is within 40 m, it charges:

1. it claims the world blackboard fact `WildlifeBuffaloCharging`, so only one buffalo charges at a
   time; the others stand their ground and retry every second;
2. it runs at a point 8 m beyond the player, so it is still at full speed when it arrives, merging a
   new path toward that point every second without stopping. The path keeps a 3 to 6 m turning radius,
   so a buffalo facing away wheels round instead of stalling, and the charge sets
   `DisableDynamicAvoidance` so the buffalo does not stop and sidestep the player;
3. within 3.5 m of its centre, before its own steering swerves round the player, it sends one Crush
   stim of level 26 to every pawn within 4.5 m, about 300 health on
   the player's damage curve;
4. on a hit, or after 12 s without one, it runs on to a point 12 m past the player, steering round
   them again;
5. it stands for 2.5 to 4 s looking at the player, the player's chance to act, releases the claim and
   charges again, so the fight goes on until one of them dies or the player is more than 40 m away.

If no path reaches the player, it stands still for 20 s and then runs away (a diagnostic). The claim
is also released when the buffalo dies or its alert is interrupted, and a waiting buffalo clears a
claim older than 30 s. Farther than 40 m, it flees as in retail. The scripted buffalo of the opening taxi ride
(`Animals.Scripted.CapeBuffalo`) is unchanged.

| File | What it is |
|---|---|
| `brains/buffalobrain.source.xml` | the brain's BlackBox.AI source, the file to edit |
| `layer/mods/scripts/game/newbrains/wildlifeoverhaul_buffalo.ai.rml` | the compiled brain |
| `layer/mods/worlds/world{1,2}/generated/entitylibrary.fcb/Animals/Quadrupeds/CapeBuffalo.xml` | the archetype, pointed at the new brain |

After editing the source, compile it into the layer:

```
tools\JackAll\src\JackAll.Cli\bin\Release\net10.0\jackall-cli.exe ai pack mods\wildlife-overhaul\brains\buffalobrain.source.xml -o mods\wildlife-overhaul\layer\mods\scripts\game\newbrains\wildlifeoverhaul_buffalo.ai.rml
```

## Knocked down

The gore's Crush stim carries the detail `wildlife_knockdown`, and the plugin, `WildlifeOverhaul.dll`,
knocks the player down when one lands. The stim does its damage as any other would; the plugin
watches the health it leaves (`CFCXCountersComponentPlayer::HandleDamageStim` and `SetHealth`), and on
the next frame runs `knockout.lua` in the game's own Lua with one of two endings:

| Ending | When | What it calls | What the game then does |
|---|---|---|---|
| `Faint()` | the player survives the gore | `SetScriptedDeath(1)`, a `PlayerDied` callback, two lethal Pierce stims | `scripted_death`: falls, holsters and fades to black; 2 s later the script plays `pawn_generic_desertgetup` (`SetupPlayerForAnchorAnim`, `PlayAnim`), which lifts the black screen, then `SetScriptedDeath(0)`; when the clip reports `FinishedPlayAnim`, `SetPlayerActionMap("default")` hands control back, as the GRIN missions do, and `WildlifeKnockdownRestore()` puts back the health the gore left |
| `Die()` | the gore would kill | `BlockBuddyRescue()`, the same stims, `UnblockBuddyRescue()` 1 s later | `no_rescue`: falls, game over (the load-save screen), death ragdoll |

A killing gore is held at 1 health so that `Die()`, not the engine, picks the ending. While the
player is down or getting up from a faint, a gore does nothing; after 30 s the plugin takes another
regardless.
The engine heals on waking; the restore replaces that heal, so a knockdown neither refills health
nor costs a syringe.

| File | What it is |
|---|---|
| `src/` | the plugin: `knockdown.cpp` the hooks, `engine/lua.cpp` the game's Lua |
| `layer/plugins/wildlife-overhaul/knockout.lua` | the endings, read by the plugin at load |

`build.ps1` builds the plugin and stages it into the layer. With the plugin loaded, DevTools' Lua tab
can run `WildlifeKnockout:Faint()` or `WildlifeKnockout:Die()` once a knockdown has defined them
(the game's Lua is 4.0: there is no `true`, so a flag argument cannot work).

## The hyena

A new animal, `Animals.DLC.Hyena`, beside the retail ones, built in steps from
[the hyena research](../../docs/docs/design/attacking-animals.md#the-hyena). Built so far: the archetype,
its hunting brain, and Far Cry 3's cut hyena as its body. The archetype is a copy
of `Animals.Quadrupeds.Goat` with these changes:

| Field | Goat | Hyena |
|---|---|---|
| `Name`, `hidName` | `Quadrupeds.Goat`, `Animals.Quadrupeds.Goat` | `DLC.Hyena`, `Animals.DLC.Hyena` |
| `disEntityId` | 6 | 5,744, above every library's ids (`tmpla`'s run to 5,743) |
| `CCharacterPhysComponent` `fMass` | 50 | 60 |
| `CAnimalAgent.selAnimalSpecies` | 5 (goat: 3 m sight) | 2 (zebra: 25 m sight) |
| brain | `animalbrain.ai.rml` | `wildlifeoverhaul_hyena.ai.rml` |
| `Stim_AnimalPanic` `fRadius` | 20 | 40, so a threatened hyena brings in the pack around it |
| mesh, rig, `hidDescriptor` | the goat's | `graphics\characters\animals\hyena\`, from Far Cry 3 ([below](#far-cry-3s-animals)) |
| `CAnimal.selAnimalSpecies` | 4 | 7, a new species value playing the hyena's own clips |
| ragdoll | `goat_ragdoll.hkx` | `hyena_ragdoll.hkx`, Far Cry 3's hyena's converted |
| `CAnimalAgent` `sndAlertSound`, `sndDeathSound` | none | `0x00FF0000`, five snarls, and `0x00FF000C`, five yelps: Far Cry 3's rabid dog's ([below](#far-cry-3s-animals)) |

### The hunt

`brains/hyenabrain.source.xml` is the buffalo's brain renamed to `::WildlifeHyena/`, with its charge
moved from the alert sub-brain into the idle one and retuned. The hunt runs while the hyena is idle,
because a player close by never makes an animal threatened; its alert is retail's flee.

1. **Stalk.** While grazing, a scanner fires when the player comes within 60 m. The hyena drops its
   smart-terrain action and trots at the player (path-follow speed 2), merging a new path every 1.5 s
   without stopping. It gives up and grazes again if the player gets 80 m away. The scanner starts 4
   to 5 s after the idle brain does, because a placed hyena whose first path-find runs while its
   sector loads never moves.
2. **One bites at a time.** Within 25 m it claims the world blackboard fact `WildlifeHyenaBiting`. A
   hyena that cannot claim it trots to a point 12 m from the player on its own side, every 2 s, and
   tries again, so the pack keeps its distance round the player while one goes in.
3. **The bite.** 0.25 s after the claim, so the move to the ring has stopped, the claimant clears its
   obstacle-ahead flag and runs at a point 5 m beyond the player, at full speed, on a 1.5 to 3 m
   turning radius, with dynamic avoidance off. Within 2.5 m of its centre it rears and snaps with a
   snarl, its close attack, and 0.35 s in sends one Cut stim of level 18, 100 health on the player,
   to every pawn within 3 m. It does not knock the player down.
4. **Back off.** After the bite, or 7 s without one, it wheels away on the same turning radius to a
   point 12 m from the player on its own side, avoidance still off so the player in front of it does
   not hold it still. There it turns avoidance back on, stands 1.5 to 3 s looking at the player,
   releases the claim, and tries again 3 s later, so a waiting hyena gets the next turn.
5. **Shot at.** Gunfire, a hit or a panicking animal nearby makes it threatened: it drops the hunt
   and flees as retail animals do, and hunts again once it calms down within 60 m.

The claim goes as the buffalo's does: on death, when the hunt is interrupted, and from a waiting hyena
after 90 s, longer than any turn. If no path reaches the player, the claimant stands 3 s and starts
the hunt over.

Shot dead it plays its own death clip and then goes limp (ragdoll control 3).

A hyena that stands at 12 m facing away from the player sometimes does not move on its next charge
until the 7 s run out: the path is found, but the follow does not start from a standstill turned
away. On the test range three hyenas bit 3 to 5 times a minute, about 11 s apart.

After editing the source, compile it into the layer:

```
tools\JackAll\src\JackAll.Cli\bin\Release\net10.0\jackall-cli.exe ai pack mods\wildlife-overhaul\brains\hyenabrain.source.xml -o mods\wildlife-overhaul\layer\mods\scripts\game\newbrains\wildlifeoverhaul_hyena.ai.rml
```

The fragment, `layer/mods/worlds/{world1,world2,testrange}/generated/entitylibrary.fcb/Animals/DLC/Hyena.xml`,
matches no retail archetype, so JackAll appends it to the `Animals` group. To spawn one from
DevTools: on the Spawner tab press Datsun, copy the `SpawnEntityFromArchetype` line the Lua tab
shows, and run it again with `"Animals.DLC.Hyena"` in place of the Datsun's archetype.

### Where hyenas live

`placement/place_animals.py` places six packs of three in each world, near retail herds of grazers,
as world sector fragments under `layer/mods/levels/`. It takes the biggest herds first, no two packs
within 400 m. A pack stands 35 to 55 m out from a grazer, away from its herd's centre, and passes four
checks:

- at least 30 m from every grazer of the herd, because a panicking animal alarms every other within
  20 m, whatever its species, and a hyena should not flee with its prey;
- on dry navmesh in the same connected region as the grazer;
- on ground rising no more than 2 m across the pack, read from the sectors' `.sdat`;
- 10 m clear of every static object, such as rocks, trees and buildings.

Each hyena copies the nearest grazer's instance, its baked lighting included, and joins its sector's
`main` layer, so a killed one comes back when the sector reloads, as retail animals do. Its ids start
at `2099000001000000000`. The retail sectors it reads are decoded once into the main tree's
`tmp/derived/placement-sectors`.

| World | Packs (centre of the first hyena) |
|---|---|
| 1 | (2139, 3910), (1115, 2833), (2747, 4048), (1116, 2260), (1403, 1396), (2410, 1395) |
| 2 | (1731, 1046), (3001, 3709), (2323, 3963), (1453, 3855), (1335, 2584), (3602, 3207) |

## The snake

A new animal, `Animals.DLC.Snake`, on Far Cry 3's `snake_01` (its rig, its clips on species 8), a 4 m
snake. Its archetype is the hyena's with these changes:

| Field | Hyena | Snake |
|---|---|---|
| `disEntityId` | 5,744 | 5,746 |
| `CCharacterPhysComponent` `fMass` | 60 | 8 |
| capsules (stand, crouch, swim) | the goat's, 0.45 m round | lying along the body, 0.25 m round, 0.3 m up |
| speeds: walk, jog, run | 0.86, 3.8, 4.55 | 0.6, 1.5, 3 |
| `CAnimalAgent.selAnimalSpecies` | 2 (zebra: 25 m sight) | 5 (goat: 3 m sight) |
| `Stim_AnimalPanic` `fRadius` | 40 | 20 |
| brain | `wildlifeoverhaul_hyena.ai.rml` | `wildlifeoverhaul_snake.ai.rml` |
| `sndAlertSound`, `sndDeathSound` | the dog's snarls and yelps | its own hiss and death from Far Cry 3 (`001a4077`, `001ae3a4`) |

Its skin is Far Cry 3's `Snake_02` material baked into one texture: the grey `snake_03_d` times the
blotched `snake_pattern01`, which Far Cry 3's shader multiplies at run time and Far Cry 2's cannot.

`brains/snakebrain.source.xml` is the hyena's brain with the hunt taken out. While idle, 4 to 5 s
after the idle brain starts:

1. **Rear.** A player within 6 m makes it stop, rear facing them and hiss.
2. **Strike.** Within 1.6 m it strikes, the attack clip and one Cut stim of level 18, 100 health, to
   every pawn within 2 m, 0.3 s in; again every 2.5 s while the player stays.
3. **Settle.** Once the player is 8 m off, it lowers its head and goes back to idling.

Shot at, it is threatened and slithers off as retail animals flee. Shot dead, it stays where it died,
held in its last pose: its branch of the MOVE death state runs with ragdoll control 0, which keeps the
ragdoll out and plays no clip. Every control that wakes the ragdoll (1 to 3) lets Far Cry 3's
converted snake ragdoll fling the dead snake 20 to 90 m into the air; joints re-hung along its body,
collision filters along it and heavy damping each lowered the throw but none stopped it. Lying flat it
is hard to hit; reared, it is not.

`placement/place_animals.py` places 12 snakes per world, 300 m apart, each 2.5 m from a rock
(`graphics\terrain\rocks`), on walkable navmesh, dry, on ground rising no more than 0.8 m under it,
2 m from every static object and 40 m from any building, road furniture or point where people stand.

## The ostrich

A new animal, `Animals.DLC.Ostrich`, on Far Cry 3's cassowary as it is (its rig, clips and model on
species 9). Its archetype is the hyena's with `disEntityId` 5,747, speeds 1.2, 3.5 and 6 for walk, jog
and run, the panic stim's 20 m, `wildlifeoverhaul_ostrich.ai.rml`, and Far Cry 3's cassowary alert
call (`00195c10`) and, for its death, the grunts of its close attacks (`00195c0f`), since Far Cry 3
gives it the dog's death yelps.

`brains/ostrichbrain.source.xml` is the snake's brain with other distances and a kick:

1. **Flee.** A player who comes near is a threat and it runs off, as zebras do.
2. **Warn.** Idle and calm, a player within 8 m makes it stop, turn to them and call.
3. **Kick.** Within 2.5 m, idle or fleeing, it kicks: the cassowary's attack clip and one Crush stim
   of level 22 with the knockdown detail, to every pawn within 2.5 m, 0.35 s in; 168 health and the
   player knocked down, as the buffalo's gore does. Again every 3 s while the player stays.

Shot dead it plays Far Cry 3's die clip and then goes limp, ragdoll control 3, as Far Cry 2's NPC
deaths play; its ragdoll alone drops it into a tangle of upturned legs.

`placement/place_animals.py` places groups of three beside retail herds as it places hyena packs, 400 m
apart and 200 m from any pack's herd: 6 groups in world 1, 2 in world 2.

## The lion

A new animal, `Animals.DLC.Lion`, a lioness on Far Cry 3's Sumatran tiger (`sumatran_tiger`, its rig
and clips on species 10), lion-sized. Its archetype is the hyena's with `disEntityId` 5,748, `fMass`
120, speeds 1, 2 and 8, `wildlifeoverhaul_lion.ai.rml`, and the tiger's pounce roars (`001aa580`) and
close-attack snarls (`001aa57b`) for its alert and death. The tiger has no sneak, so its fast walk,
the pace its brain stalks at, is its walk.

`brains/lionbrain.source.xml` is the hyena's hunt with three changes: it stalks a player within 50 m
and gives up at 70 m, its bite is a pounce (`start_lion_pounce`, the tiger's pounce), and the pounce
is one Crush stim of level 26 with the knockdown detail: about 300 health and the player knocked down
(health reads about −1,900 while the player lies knocked down, and comes back on waking). The pride
takes turns as a hyena pack does. Shot dead it plays its own death clip and then goes limp (ragdoll
control 3).

The coat is the tiger's with its stripes painted out by `build_fc3.py`'s `lioness`: a pixel much
darker than the fur around it is a stripe, refilled from that fur with its grain mirrored across the
stripe's edge, and the whole coat turned tawny, the tiger's white fur taking a third of the colour.
The eye, nose and mouth, the tail's black tip and the small inserts keep their paint
(`TIGER_FEATURES`). The mesh's slots draw the eyes, fur cards on the cheeks and under the belly, and
the body. The cards' grey strands are coloured tawny with their alpha cut hard, and drawn with the
birds' Generic material, alpha-tested, since `Skin` draws cards solid whatever their alpha, and with
its specular colours zeroed, since the birds' white specular map lights strands white in the sun.

`placement/place_animals.py` places 3 prides of three in world 1 beside herds, as it places the
ostriches; world 2's herds with room are all taken by hyenas and ostriches.

## The leopard

A new animal, `Animals.DLC.Leopard`, Far Cry 3's leopard as it is (`leopard_01`, its rig and clips on
species 12). Its archetype is the lion's with `disEntityId` 5,750, `fMass` 60, speeds 1, 2.5 and 9,
`Stim_AnimalPanic` `fRadius` 20 and `wildlifeoverhaul_leopard.ai.rml`, and Far Cry 3's leopard pounce
roars (`001a400a`) and close-attack snarls (`001a400e`) for its growl and death. Unlike the lion it
shies from people.

`brains/leopardbrain.source.xml` is the ostrich's brain with its warning call made a slink and its
kick a pounce:

1. **Slink.** A player within 30 m makes it drop its smart-terrain action, growl once, and move to a
   point 45 m from the player on its own side, again every 2 s, at its fast walk, the leopard's sneak,
   so it creeps off crouched (the hyena's shadow tasks). It goes back to its idle once the player is
   50 m off.
2. **Pounce.** A player within 4 m, idle or slinking or fleeing, is pounced on 0.4 s later: one Crush
   stim of level 26 with the knockdown detail to every pawn within 3.5 m, about 300 health and the
   player knocked down; again every 4 s while the player stays.
3. Shot at, it flees as retail animals do. Shot dead it plays its own death clip and then goes limp
   (ragdoll control 3).

`placement/place_animals.py` places 4 leopards in each world, 600 m apart, each alone 3 m from a rock
of an outcrop, three rocks within 15 m, and 150 m from any settlement. Most of Far Cry 2's trees are
painted vegetation, not placed objects, so trees nearby are not looked for.

## The bushpig

A new animal, `Animals.DLC.Bushpig`, Far Cry 3's boar as it is (`boar`, its rig and clips on species
13). Its archetype is the ostrich's with `disEntityId` 5,751, `fMass` 70, speeds 1, 3 and 6.5 and
`wildlifeoverhaul_bushpig.ai.rml`, and the boar's alert grunts (`000a4770`) and butt grunts
(`000a4768`) for its alert and death; the boar's death clip carries only a bank many animals share.

`brains/bushpigbrain.source.xml` is the ostrich's brain with its kick a butt: it grunts and watches a
player within 8 m when calm, flees when threatened, and butts one who gets within 3 m, idle or
fleeing (`start_bushpig_butt`, the boar's close-attack butt): one Crush stim of level 22 with the
knockdown detail to every pawn within 3 m, 168 health and the player knocked down. It dies into its
ragdoll as retail animals do: under ragdoll control 3 its own death clip never plays, and it stands
frozen.

`placement/place_animals.py` places 5 sounders of three in each world, 500 m apart, on dry walkable
ground by water: water deeper than 0.3 m within 12 to 24 m, none under the pigs, the three on one
navmesh, level within 2 m, 2 m clear of static objects and 40 m from any settlement.

## The village dog

A new animal, `Animals.DLC.VillageDog`, Far Cry 3's pitbull as it is in its beige coat
(`dog_pitbull`, its rig and clips on species 14). Its archetype is the leopard's with `disEntityId`
5,752, `fMass` 25, speeds 1.2, 3.5 and 8 and `wildlifeoverhaul_dog.ai.rml`, the pitbull's double
barks (`0013dfd8`) for its alert, and the rabid dog's yelps, as the hyena's, for its death. Its mesh's
slots draw the eyes and mouth (painted on the coat's texture), the collar, and the body. Its coat's
neighbour map is specular, so a flat mask stands in, as for the leopard.

`brains/dogbrain.source.xml` is the leopard's with its slink turned round: a stranger within 15 m
makes it bark and keep 7 m from them, re-aiming every 2 s and barking again each time, until they are
25 m off. Within 2 m it lunges barking (`start_dog_bark`, the pitbull's attack bark) with no hit: the
lunge's stim task is cut out. Shot at, it flees; shot dead it plays its own death clip and goes limp
(ragdoll control 3).

`placement/place_animals.py` places 4 dogs in each world's town, Pala in world 1 and Mosate Selao in
world 2: on dry walkable ground within 120 m of the town's point and 40 m of a building, 2 m clear of
static objects, 30 m apart.

## The baboon

A new animal, `Animals.DLC.Baboon`, Far Cry 3's macaque as it is until its reskin (`macaque`, its rig
and clips on species 15). Its archetype is the hyena's, so a threatened baboon brings in the troop
around it, with `disEntityId` 5,753, `fMass` 25, speeds 1, 3 and 7 and
`wildlifeoverhaul_baboon.ai.rml`, and the macaque's alarm calls (`001a4195`) and chatter (`001aa483`)
for its alert and death. Its mesh's first slot draws fur cards, the macaque's `macaque_fur_d` coloured
to its coat with their alpha cut hard, drawn alpha-tested by Generic; its second, named `Macaque_Fur`,
the body.

`brains/baboonbrain.source.xml` is the hyena's hunt made a bluff: a player within 20 m sets one male
charging at a point 4 m short of them while the rest of the troop hold 16 m off; he bites (the
macaque's alarm rearing, 100 health, no knockdown) only a player within 2 m, backs off to 16 m after
the bite or 7 s, and the next may go. It gives up at 30 m. Playing its call as a male sets off made the
whole troop bolt, so it calls only at a bite. Shot dead it plays its own death clip and goes limp.

`placement/place_animals.py` places 3 troops of six in each world, 800 m apart, round one rock of an
outcrop as a leopard lies up: each 4 m from the rock, on ground rising no more than 1 m, 150 m from
any settlement.

## Birds

Three flocks, each a copy of the retail birds' archetype as the fish shoal is (`build_fc3.py`'s
`FLOCKS`), on Far Cry 3's rig, model and one looping clip, with the birds' Generic material, its
specular zeroed so dark birds do not flash white:

| Flock | Far Cry 3 bird, clip | Units | Zone radius, height | Speed | Yaw noise, banking |
|---|---|---|---|---|---|
| `Animals.DLC.Crows` (5,756) | `bird_crow`, its flapping flight | 2 × 4 | 35 m, 6 m | 7 m/s | 200, retail |
| `Animals.DLC.Eagle` (5,757) | `black_eagle`, its soaring | 1 | 80 m, 10 m | 10 m/s | 15, 0.8 |
| `Animals.DLC.Vultures` (5,758) | `vulture`, its glide | 5 | 50 m, 8 m | 7 m/s | 20, 0.9 |

With little yaw noise a unit flies straight until its zone's edge turns it back, banked, so the eagle
and the vultures round their zones' edges rather than wander. Like the retail birds, every flock
climbs out of sight at dusk.

`placement/place_animals.py` places 6 flocks of crows in each world 15 m over settlements, 600 m
apart; 3 eagles 45 m over the highest ground, 1,200 m apart; and 2 flocks of vultures 40 m over the
open country, 1,200 m apart.

### Vultures at a kill

`Animals.DLC.Vulture` (5,759) is a vulture on the ground, Far Cry 3's (`vulture`, species 18), on the
ostrich's archetype with the retail animal brain, `fMass` 8, speeds 0.5, 1 and 3, a capsule of 25 cm
radius, and its calls (`0019586e`) and ground death (`001ae36b`). It idles, flaps its wings and eats;
frightened, it flaps off low, its run its hovering flap, since an animal cannot leave the ground.
Shot dead it falls by its own clip, wings out.

`placement/place_animals.py` places 4 carcass sites in each world, 1,000 m apart, on open ground in
the wild: a wildebeest ribcage and two cuts of raw meat (`OA_DetailObjects` props), three vultures
2.5 m round it facing in, and a flock of vultures circling 35 m above. No lying carcass is an
archetype a placement can name; the meat says the kill is fresh.

## The tortoise and the crab

Two small animals, each Far Cry 3's as it is, on archetypes copied from the ostrich's:

- **`Animals.DLC.Tortoise`**, the giant tortoise (`gtortoise`, 1.6 m long, species 16), `disEntityId`
  5,754, `fMass` 150, speeds 0.2, 0.25 and 0.3, its hurt hiss (`001ae391`) and death (`001ae389`).
  `brains/tortoisebrain.source.xml` is the ostrich's brain with its kick a hide and the hit cut out: it
  watches a player within 8 m and pulls into its shell, the shrinking clip as a one-shot, again every
  2 s while one stays within 4 m. Neither gunfire nor a player close by sets off its flee on the retail
  brain; should it run, its run is the same shrinking loop, which goes nowhere. Shot dead it plays its
  own death clip.
- **`Animals.DLC.Crab`**, the crab (`crab`, 32 cm across, species 17), `disEntityId` 5,755, on the
  retail animal brain (`::AnimalBrain`), with a capsule of 7 cm radius in place of the ostrich's 45 and
  speeds 0.3, 0.8 and 1.2: it idles and scuttles off when frightened. It has no sound, a diffuse
  alone, so a flat normal map stands in, and dies by its own clip.

`placement/place_animals.py` places 10 tortoises in each world, 400 m apart, each alone at a sector's
centre on dry walkable ground level within 0.8 m and 40 m from any settlement; and 8 groups of three
crabs, 400 m apart, at the water's edge, water deeper than 0.3 m within 1.5 to 3 m, by the same rules
as the bushpigs' sounders.

## The crocodile

A new animal, `Animals.DLC.Crocodile`, on Far Cry 3's crocodile as it is (its rig and clips on species
11). Its archetype is the snake's (low and long) with `disEntityId` 5,749, `fMass` 300, speeds 0.5, 2
and 3.5, `wildlifeoverhaul_crocodile.ai.rml`, and Far Cry 3's crocodile alert hisses (`001a3f4e`) and
long roars (`001a3f4b`) for its alert and death. It has no plain idle, grazing or turns, so it lies in
its aware cycle, rears in its alert cycle and walks and turns on its walk and jog; its bite is the lunge
of its goat kill.

`brains/crocodilebrain.source.xml` is the snake's brain with other distances: a player within 8 m makes
it rise, jaws open, and hiss; within 3 m it lunges and bites, one Crush stim of level 26 with the
knockdown detail to every pawn within 3.5 m, 0.4 s in: about 300 to 500 health and the player knocked
down; again every 3 s. Shot dead it plays its own death clip, rolls onto its side and lies still
(ragdoll control 3).

`placement/place_animals.py` places 7 crocodiles per world on banks, 300 m apart: dry walkable ground
at most 0.8 m above the water and level within 0.6 m, with water at least 1 m deep within 4 m, 40 m
from any settlement, facing the water.

## Fish shoals

A new archetype, `Animals.DLC.FishShoal`: the birds' flock, `Animals.Winged.Birds`
([Flocks](../../docs/docs/engine-internals/flocks.md)), on Far Cry 3's river fish. Fourteen fish swim
in a zone 6 m round, in three subgroups, one per model, all on Far Cry 3's swim clip. They show only
under water: from above, the water hides whatever is below its surface.

| Field | Birds | FishShoal |
|---|---|---|
| `disEntityId` | 20 | 5,745 |
| `SubGroups` | 4 + 5 + 4 + 5 birds on four flap clips | 5 `river_fish02`, 4 `river_fish03`, 5 `river_fish_04` |
| `fZoneHeight`, `fZoneRadius` | 4, 30 | 1.5, 6 |
| `fForwardSpeed` | 5 | 1.5 |
| `fPitchSoftMax` | 12 | 6 |
| `iNbWanderers` | 8 | 4 |
| `fBankingAmount` | 0.5 | 0.2 |
| `fSphereDistance`, `fSphereRadius` | 5.5, 5 | 2, 1.5 |
| separation, alignment and cohesion radius | 5, 7.5, 9 | 1.5, 2.5, 3.5 |

A flock climbs out of sight at dusk and comes back at dawn. The plugin's `src/shoals.cpp` sets the
climb rate of every flock whose default model is the fish to 0 as the flock is made, so shoals stay in
the water all night; the birds are left alone.

`placement/place_animals.py` places up to 24 shoals per world, no two within 120 m, where the water is
at least 2.5 m deep over a disc 7 m round, the zone and a metre more, and a bank is within 20 m. A
shoal sits halfway between the surface and the highest bed under that disc, and its `fZoneHeight` is
the least depth there less a metre, at most 3 m. World 1 has little deep water by a bank and gets 8,
world 2 gets 24. Their ids follow the hyenas'.

## Far Cry 3's animals

`fc3/build_fc3.py [animal...]` builds each new animal from a Far Cry 3 donor into the layer, with
`jackall-cli`: the donor's rig (`skeleton from-fc3`), ragdoll (`hkx from-fc3`, against the goat's),
mesh (`xbg from-fc3`) and clips (`mab from-fc3`), its textures joined from Far Cry 3's split top
mip, and materials copied from a Far Cry 2 animal's with the textures swapped. Each animal keeps its
donor's model and textures as they are, until its behaviour, placement and animations are done; a
real animal's model then goes on the donor's rig. It clones a Far Cry 2 animal's movement branches
onto the new species value (`move clone-channel`), stages every animal's together as MOVE fragments,
lists every animal's new clips in each world's depload beside their donors' (one fragment per
resource that lists a donor, holding all the animals' clips, so building one animal keeps the
others'), and points the archetype at all of it. Each of an animal's actions, such as the hyena's bite, gets a one-shot MOVE state
(`Hyena_Bite`) and a state in the animals' GOSM, entered from idle on `start_<animal>_<action>`,
both as fragments. An animal's alert and death voices are a random container from a donor's Far Cry
3 bank (`spk from-fc3`), each made a Far Cry 2 bank in `layer/mods/soundbinary/` (`spk new --like`
a zebra bank, then `spk encode`), counting up from Wildlife Overhaul's `0x00FF0000`. Its inputs are
the main tree's `tmp/derived/fc3-animals`, `tmp/derived/fc3-sounds` and `tmp/gamefiles`, and for the
hyena `tmp/derived/fc3proto-animals`.

| Animal | Far Cry 3 donor | Movement cloned from | Species | Alert, death |
|---|---|---|---|---|
| Hyena | the cut hyena of the 28 Sep 2012 Xbox 360 prototype (`hyena.xbg`, its own clips) | goat (4) | 7 | the rabid dog's snarls (`0016dcc3`, container `0x001A42A1`), yelps (`001ae4c1`, `0x001AE4BF`): Far Cry 3 gave the hyena none |
| Snake | `snake_01` (its own clips) | goat (4) | 8 | its hiss (`001a4077`), death (`001ae3a4`), every sample of each |
| Ostrich | cassowary (`cassowary.xbg`, its own clips) | goat (4) | 9 | its alert call (`00195c10`), close-attack grunts (`00195c0f`) |
| Lion | Sumatran tiger (`sumatran_tiger.xbg`, its own clips), repainted a lioness | goat (4) | 10 | its pounce roars (`001aa580`), close-attack snarls (`001aa57b`) |
| Crocodile | crocodile (`crocodile.xbg`, its own clips) | goat (4) | 11 | its alert hisses (`001a3f4e`), long roars (`001a3f4b`) |
| Leopard | leopard (`leopard_01.xbg`, its own clips) | goat (4) | 12 | its pounce roars (`001a400a`), close-attack snarls (`001a400e`) |
| Bushpig | boar (`boar.xbg`, its own clips) | goat (4) | 13 | its alert grunts (`000a4770`), butt grunts (`000a4768`) |
| Village dog | pitbull (`dog_pitbull.xbg`, its own clips) | goat (4) | 14 | its double barks (`0013dfd8`), the rabid dog's yelps (`001ae4c1`, `0x001AE4BF`) |
| Baboon | macaque (`macaque.xbg`, its own clips) | goat (4) | 15 | its alarm calls (`001a4195`), chatter (`001aa483`) |
| Tortoise | giant tortoise (`gtortoise.xbg`, its own clips) | goat (4) | 16 | its hurt hiss (`001ae391`), death (`001ae389`) |
| Crab | crab (`crab.xbg`, its own clips) | goat (4) | 17 | none |
| Vulture | vulture (`vulture.xbg`, its own clips) | goat (4) | 18 | its calls (`0019586e`), ground death (`001ae36b`) |
| Fish | `river_fish02`, `03` and `_04` on `spine_ref`, the swim clip | none: a flock | none | none |

A flock, the fish, takes no MOVE branches, ragdoll or brain: its rig, clip and meshes, each mesh with
a copy of the birds' material, and its archetype, a copy of the birds' with one subgroup per mesh.
`river_fish01` is left out: its material has no textures.

Each animal's skin material sets the `Skin` shader's `PalmColor` and `SkinColor` to white, since the
shader tints by vertex colour and the vertex colours meant something else to Far Cry 3.

The hyena's files are big-endian Xbox 360 ones, which the `from-fc3` commands read as they read the
PC's. Its textures are tiled; Noesis's `dunia_xbt.py` plugin untiled their top levels into
`tmp/derived/fc3proto-animals/untiled/hyena/` once (`SOURCE.txt` there), and the build encodes them
again with their mips, its normal map moved from red and green into Far Cry 2's alpha and green. Its
mane and tail are cards cut out by the diffuse's alpha, drawn with the birds' Generic material,
alpha-tested, as the lion's fur cards are. Its mesh names its slots wrongly: the first draws the eyes, the second the
mane and tail, the third the body.

Everything it writes into the layer is in git and ships; what it makes on the way, such as the joined
DDS textures and the clip maps, stays in a temporary folder. Run it again after changing an animal.

## Testing

Run `build.ps1` first so the layer carries the plugin. The GOG install carries Vehicle Overhaul's
layer, so build it in alongside:

```
tools\JackAll\src\JackAll.Cli\bin\Release\net10.0\jackall-cli.exe mod build --game "C:\Games\Far Cry 2" --layer mods\vehicle-overhaul\layer --layer mods\wildlife-overhaul\layer
```

Buffalo stand in world 1 at about (1,318, 2,786), a herd of four, and (3,816, 2,322), two; and in
world 2 at Rail Xing, (3,944, 2,824). Fire a shot near one from closer than 40 m.

`tests/hyena_hunt.py` is the hyena's fc2drive test: on the test range, three hyenas spawned 50 m
north of a player who stands still, watched for a minute. It checks that each comes within 20 m,
that one bites, and that never two are within 4 m at once. The range needs DevTools' range layer
in the same build.

A shoal to dive to: in world 1 by the fishing village on stilts, swim to (2268, 3213) and dive; the
shoal is a few metres north, about 1.5 m down.
