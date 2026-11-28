# Changelog

Notable changes to Wildlife Overhaul, loosely following
[Keep a Changelog](https://keepachangelog.com/en/1.0.0/).

## [Unreleased]

### Added
- **Hyenas hunt.** A hyena stalks the player from 60 m, rears and snaps, and backs off; in a pack one
  bites at a time while the others keep 12 m off.
- **Hyenas live in the wild.** Six packs of three in each world, near grazing herds but out of their
  panic, hunt a player who comes within 60 m.
- **The hyena is a spotted hyena.** Far Cry 3's cut hyena, recovered from an Xbox 360 prototype: its
  own model, rig, walk, trot, run, feeding and alert clips, a bite, and a death of its own.
- **Crocodiles wait on the banks.** Far Cry 3's crocodile lies at the water's edge, hisses when you come
  near and lunges to knock you down if you step close; seven in each world.
- **Lions hunt in the north.** Tawny lionesses, made from Far Cry 3's tiger with its stripes painted
  out, stalk you and pounce, knocking you down; three prides in world 1.
- **Leopards lie up on rock outcrops.** Far Cry 3's leopard creeps away from you, but come on one
  unawares and it pounces, knocking you down; four in each world.
- **Birds over Africa.** Crows flap over the settlements, a black eagle soars over the hills, and
  vultures circle over the open country, all Far Cry 3's.
- **Vultures at kills.** Four picked-over kills in each world, vultures eating at them and more
  circling above; walk up and the ones on the ground flap off.
- **Tortoises and crabs.** Far Cry 3's giant tortoise plods across the open ground and pulls into its
  shell when you come close; its crabs sit in threes at the water's edge and scuttle off.
- **Baboon troops sit on the rocks.** Come within 20 m and a male charges at you, pulling up short; step
  into him and he bites. Three troops of six in each world.
- **Dogs roam the towns.** In Pala and Mosate Selao, Far Cry 3's pitbull barks at strangers and follows
  them at a distance; step too close and it lunges barking, but it does not bite.
- **Bushpigs root by the water.** Far Cry 3's boar, in sounders of three, bolts from you but butts you
  down if you corner it; five sounders in each world.
- **Ostriches roam beside the herds.** Far Cry 3's cassowary runs from you, but get within reach and it
  kicks you to the ground.
- **Snakes lie by rocks in the wild.** Far Cry 3's snake rears and hisses when you come within 6 m and
  strikes when you step close; 12 in each world.
- **Fish swim in lakes and rivers.** Shoals of Far Cry 3's river fish, seen when you dive, by day and
  by night: 8 in the north, 24 in the south.
- **The hyena has a voice.** It snarls as it rears to bite and yelps as it dies, with Far Cry 3's
  rabid dog's sounds.

### Changed
- **Needs FCSE 1.5.0.** Built for its plugin API 10; an older FCSE leaves this mod unloaded and says
  so in `fcse.log`.
- **Needs a JackAll newer than 1.9.0, or a Vortex extension newer than 0.8.0.** The animals'
  animations ship as their own copies of the goat's, where they replaced five of the game's animation
  states whole, so they install alongside other mods that change those states.
