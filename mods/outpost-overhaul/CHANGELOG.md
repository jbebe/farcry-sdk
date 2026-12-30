# Changelog

Notable changes to Outpost Overhaul, loosely following
[Keep a Changelog](https://keepachangelog.com/en/1.0.0/).

## [1.0.1] - 2026-12-30

### Fixed
- **Crash with Redux and Realism+**: with a mod that changes the patrols' cars or crews, a patrol
  could come out with more men than its car has seats, which crashed the game, or with both factions
  in one car. A patrol now carries one soldier per seat of the car it really has, all of the guard
  posts' faction.

## [1.0.0] - 2026-12-11

### Added
- **Guard posts change sides.** A guard post whose garrison is dead turns friendly when you step
  within 50 m of it: its guards come back and leave you and your buddies alone. They keep their
  faction and do not fight for you. A guard the game has unloaded alive does not hold his post.
- **Posts turn back** after 7 in-game days without a visit within 50 m (`ResetDays` in the Mod
  Configuration Menu), and at once when you kill one of their guards.
- **Map icons by side**: hostile posts are red, friendly ones the game's own, and each post's side is
  saved with the game. With Map Overhaul installed the icons stay the game's own.
- **A count of your posts**: taking a post shows the game's own message at the top of the screen,
  "3/57 Guard Posts on your side", counting both parts of the country, in each of the game's
  languages.
- **Fully crewed patrols**: every road patrol of both worlds carries a soldier in each seat of its
  vehicle.
- **One faction**: guard posts, patrols and convoys leave each other alone, the two posts the game
  crews with the other faction's soldiers included.
- **Patrols on foot**: half of the land patrols come out on foot, 2 to 4 soldiers walking the
  patrol's own road (`FootShare`, in percent).
- **Civilians on the road**: a quarter of the driving patrols are civilians, one or two in a
  Wrangler, a Datsun or a big truck (`CivilianShare`, in percent). Nobody shoots them, they shoot
  nobody, and they sound their horn as they pass you.
