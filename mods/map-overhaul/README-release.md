# Map Overhaul

The drawn map and the GPS are gone. You carry a used military topographic sheet of the country instead,
and a compass, and you find yourself on the paper the way you would on a real one.

## What it does

- **A real map.** Each world is a 1:3 600 topographic sheet drawn from the game's own terrain: height
  tints, contours every 10 m, rivers and lakes, roads and tracks, the railway, every building and the
  places by name. Leboa-Sako in the north and Bowa-Seko in the south are two sheets of one series.
- **The previous owner's notes** in blue ballpoint: the guard posts, safe houses, arms dealers and bus
  stops, and a word on each place from the game's own text.
- **No you-are-here arrow.** The map shows only your mission's targets and the places with a job waiting for
  you, with the game's own icons, each at its place on the paper.
- **Folded or open.** The map comes out folded down to the part of the sheet you are in, in your left
  hand, with the compass in your right. R puts it away and takes out the whole sheet, held open in both
  hands; R again folds it to where you are now. Running, you carry it folded.
- **Paper** creased at its folds, worn and wrinkled, one corner curling, folded a little badly, and lit
  by the sun and shade around you.
- **Reading.** The sheet stays level as you look up and down past it, and holding the left mouse button
  brings it close.
- **A compass in place of the GPS**, its needle swinging round to north as you turn. The GPS is gone
  from your hands and from the vehicles' dashboards, in a save from before the mod too.
- **In a vehicle** the folded map is held behind the steering wheel, and you look down to read it. R
  swaps it for the compass in the same hand. The boats and the quad keep their own animations.
- **A diamond receiver** on your belt in place of the GPS's diamond light: it beeps when an unopened
  diamond case is within 50 m, faster as you near it, while the map, the compass or the monocular is
  out. The opening mission and the tutorial tell you to take out the map.
- **Plain road signs**: no arm coloured toward the job you are on.

## Controls

| Key | What it does |
|---|---|
| The map key | Take the map out or put it away, as in the game |
| R | On foot, swap the folded map and the open sheet; in a vehicle, swap the map and the compass |
| Left mouse button, held | Read the sheet close |
| Right mouse button | The monocular, as in the game |

## Requirements

- **FCSE 1.5.0 or later**, on Far Cry 2 1.03 (Steam or GOG).
- **JackAll 1.10.0 or the Vortex extension 0.8.1, or later**, to install it. Older versions can't merge
  the map's animations.

## Installing

This archive is a JackAll layer: `mods\` at its root is game data, `plugins\` is the FCSE plugin, and
both installers read that same shape.

- **Vortex**: with the Far Cry 2 extension installed, drop the zip in and enable it.
- **JackAll**: add the zip in the app, or from the command line:

```
jackall-cli mod build   --game "C:\Games\Far Cry 2" --layer map-overhaul.zip
jackall-cli mod restore --game "C:\Games\Far Cry 2"
```

`mod restore` is the uninstall, and removes the plugin too.

A save from before the mod works: the GPS you carry becomes the compass. Before removing the mod, load
your save and save it again with 1.0.2 or later. A save last written by an older version shows only your
hand in place of the map without the mod: install it again, load, save, then remove it.

## Language

The sheets are printed and annotated in English. The opening mission's objective and the tutorial hints
about the receiver are in every language the game ships.

## Compatibility

- **Inventory Overhaul** works alongside it, notebook included.
- **Other mods that replace the map's textures or its model** will clash with this one.

## Known limits

- The mission icons on the map are the game's own.
