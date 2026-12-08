# Changelog

Notable changes to Outpost Overhaul, loosely following
[Keep a Changelog](https://keepachangelog.com/en/1.0.0/).

## [Unreleased]

- The mod's skeleton
- Every road patrol of both worlds carries a soldier in each seat of its vehicle, and the vehicle
  brain's patrol plan seats the passengers too
- A guard post whose garrison is dead turns friendly when you step within 50 m of it: its guards
  come back and leave you and your buddies alone, until 7 in-game days pass without a visit
  (`ResetDays` under `[OutpostOverhaul]`), or until you kill one of them. They keep their faction
  and do not fight for you. A guard the game has unloaded alive does not hold his post
- Hostile posts show red map icons, friendly ones the game's own; each post's side is saved with the
  game. With Map Overhaul installed the icons stay the game's own
- Guard posts, patrols and convoys are one faction and leave each other alone: the two posts the game
  crews with the other faction's soldiers are put in it too
- Half of the land patrols come out on foot, 2 to 4 soldiers walking the patrol's own road
  (`FootShare` under `[OutpostOverhaul]`, in percent)
- A quarter of the patrols that drive are civilians, one or two in a Wrangler, a Datsun or a big
  truck (`CivilianShare` under `[OutpostOverhaul]`, in percent): nobody shoots them, they shoot
  nobody, and they sound their horn as they pass you
- Taking a post shows the game's own message at the top of the screen, "3/57 Guard Posts on your
  side": the posts on your side now, in both worlds, in each of the game's languages
