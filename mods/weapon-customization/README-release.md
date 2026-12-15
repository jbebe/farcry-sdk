# Weapon Customization

Attachments and fire modes for the player's guns in Far Cry 2, chosen on one key: a suppressor, a laser,
sights and unfolded stocks. Work in progress; nothing here is released yet.

- **Weapon customization key**, B by default and rebindable in Options > Controls. Tap it to change the
  fire mode of the gun in hand; hold it for two seconds to open the accessory selector.

## Requirements

- **FCSE 1.5.0 or later**, on Far Cry 2 1.03 (Steam or GOG).
- **JackAll or the Vortex extension**, to install it.

## Installing

This archive is a JackAll layer: `mods\` at its root is game data, `plugins\` is the FCSE plugin.

```
jackall-cli mod build   --game "C:\Games\Far Cry 2" --layer weapon-customization.zip
jackall-cli mod restore --game "C:\Games\Far Cry 2"
```