# Changelog

Notable changes to Sound Overhaul, loosely following
[Keep a Changelog](https://keepachangelog.com/en/1.0.0/).

## [1.2.0] - 2026-12-21

### Added
- **Shots echo where the two maps meet,** as on the open desert nearby: the game left that ground
  without outdoor sound.

## [1.1.1] - 2026-12-04

### Changed
- **A smaller download.** The zip leaves out the copies of the data made for DevTools' test range,
  which a game without DevTools never reads.

## [1.1.0] - 2026-11-17

### Added
- **The guns sound the same in DevTools' test range**, with their echoes and full-auto shots, as in
  the campaign.

### Changed
- **Needs FCSE 1.5.0.** Built for its plugin API 10; an older FCSE leaves this mod unloaded and says
  so in `fcse.log`.
- **Every gun's echo has its own level**, as loud as the real gun's blast: the .50 calibre rifles and
  the rocket launchers ring out loudest, the Dragunov, G3, PKM and M1903 as before, and assault rifles,
  shotguns, pistols and grenade launchers quieter.
- **Its sounds on new ids, packed from 0x00FC0000,** a block no other mod uses. Nothing sounds
  different, and saves are unaffected.
- **The Star .45 is a little quieter,** level with the Makarov. It was the hottest shot in the mod
  and sounded harsh.

### Removed
- **The Datsun's rougher, quieter idle.** The pickup idles as in the game as shipped.

### Fixed
- **Every shot plays as it was made.** Most of the mod's sounds had shipped in a layout the game
  misreads, so each started with a click and some came out muffled, in places 35 dB quieter. Worst
  hit were enemies' PKM, M249, M16, FAL, MP5, G3, sawed-off and Desert Eagle, the player's own G3,
  Ithaca, SPAS-12 and MK19, and the grenade's far blast.

## [1.0.3] - 2026-10-18

### Fixed
- **The M1903's first-person shot is heard again.** It had shipped as a faint click followed by noise,
  so only its echo came through. The silenced shotgun's shot, as heard from enemies, had the same fault
  and is fixed too.

## [1.0.2] - 2026-10-16

### Fixed
- **The NPC single shot mute works with Aiming Overhaul installed.** With both installed it could not
  find its place in the game's code, beside Aiming Overhaul's tracers, and `fcse.log` said so.

## [1.0.1] - 2026-10-09

### Changed
- **Needs FCSE 1.4.0**, rebuilt for its new plugin interface. Older FCSE no longer loads it.

## [1.0.0] - 2026-10-01

### Added
- **The game's own reverb, back.** Far Cry 2 authored reverb for its buildings, jungle, savannah and
  desert, but it only plays on an EAX sound card. The bundled DSOAL provides one in software, and the
  reverb now changes as you move between places.
- **Every building's reverb fits it**, chosen by its type and size: small, medium and large rooms, a
  hall, a hangar and a ringing metal box. Shots in a small room have a short, hard slap off its walls.
- **Walls muffle by their material**, from concrete and mud down to a bus's open windows. Open doors
  and windows let the outside in, so a house with its windows open is barely muffled.
- **New gunshots** for every single-player weapon, first and third person, from Dark Signal Weapon
  Soundscape. Full-auto weapons play a shot on every round.
- **Echoes** after every unsuppressed shot, big or small by calibre. Enemy shots echo too, and only
  the last echo of a burst rings out.
- **Distant gunfire is a crack.** From about 40 m an enemy's shot turns into its crack and echo; past
  80 m the crack is all you hear.
- **New grenade and rocket explosions**, close, medium and far.
- **A Combat music setting** in the Mod Configuration menu. With it off, fights play without music, so
  enemies can be heard, and the calm music comes back afterwards.

### Changed
- **Voices fall off like real speech**: quieter by 20 m, gone by 50 m.
- **Your own shots fill the room** with a stronger reverb send.
- **Your own pickups are never muffled.** Grabbing ammo in a safehouse sounded as if behind a wall.
- **No more distant dogs and jackals** in the ambience. Other animals stay.
- **A rougher, quieter idle** for the Datsun pickup.
