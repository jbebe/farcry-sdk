# Wristwatch

A watch on your left wrist that shows the game's time, raised on its own key, and able to
fast-forward time away from a bed.

## What it does

- **A watch worn on the inside of the left wrist**, as soldiers wear it: the game's own watch at half
  size, on a leather strap, on every one of the player's arms, seated to each. Its hands show the
  game's time.
- **A Watch control**, on 6 by default and rebindable in Options > Controls, under Misc. It raises
  the wrist to read the watch and puts the held item away, a gun or the map; pressed again, it
  lowers it. A weapon's or the map's key puts the watch away for that item, and Esc opens the pause
  menu. You cannot equip it in a vehicle or while swimming, and you cannot quicksave while it is
  raised.
- **The arm comes up from below**, the palm turned to the eye, and the right hand turns the worn
  watch's bezel. The bed raises the same view.
- **Fast-forward from the watch**: away from a bed, once a safe house is unlocked and no enemy is
  alerted, turn the dial with A and D up to twelve hours ahead and confirm with E. Unlike a bed,
  it does not heal you or save the game.
- **While the clock runs fast**, at a bed too, enemies ignore you and nothing hurts you.

## Settings

In **Options > Mod Configuration Menu**, and under `[Wristwatch]` in `bin\fcse.ini`:

| Setting | Values | Default |
|---|---|---|
| Fast-forward from the watch | Yes / No | Yes |

## Requirements

- **FCSE 1.5.0 or later**, on Far Cry 2 1.03 (Steam or GOG).
- **JackAll 1.9.0 or the Vortex extension 0.8.0, or later**, to install it. Older versions can't
  merge the weapon switching into the game's state machine.

## Installing

This archive is a JackAll layer: `mods\` at its root is game data, `plugins\` is the FCSE plugin, and
both installers read that same shape.

- **Vortex**: with the Far Cry 2 extension installed, drop the zip in and enable it.
- **JackAll**: add the zip in the app, or from the command line:

```
jackall-cli mod build   --game "C:\Games\Far Cry 2" --layer wristwatch.zip
jackall-cli mod restore --game "C:\Games\Far Cry 2"
```

`mod restore` is the uninstall, and removes the plugin too.

## Compatibility

- **Scubrah's Patch** has a watch on a key of its own: it replaces the same raise animation and binds
  6 to its own watch control. Install one or the other.
- **Mods that change the controls** combine with it when they ship only the sections they change,
  the way this one does. One that ships `config\defaultusercontrols.xml` or
  `config\inputactionmapcommon.xml` whole still gets the Watch control, but loses its own changes to
  the Misc controls and the gameplay action map, and the installer says so.
