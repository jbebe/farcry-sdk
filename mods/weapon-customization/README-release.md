# Weapon Customization

Attachments and fire modes for the player's guns in Far Cry 2: a suppressor, a laser, sights and
unfolded stocks. Work in progress; nothing here is released yet.

- **No key of its own.** Hold reload for a second to change the fire mode of the gun in hand; press use
  with nothing in reach to open the accessory selector, whose keys the game's hint names at the top of
  the screen.
- **Bought from the arms dealer.** The suppressor, holo sight, laser and (NATO guns only) scope mount are on the shop's
  Equipment tab, each once for the Soviet guns and once for the NATO ones. Fire modes, iron sights and
  a gun's own scope are free.

## Requirements

- **FCSE 1.5.0 or later**, on Far Cry 2 1.03 (Steam or GOG).
- **JackAll or the Vortex extension**, to install it.

## Installing

This archive is a JackAll layer: `mods\` at its root is game data, `plugins\` is the FCSE plugin.

```
jackall-cli mod build   --game "C:\Games\Far Cry 2" --layer weapon-customization.zip
jackall-cli mod restore --game "C:\Games\Far Cry 2"
```