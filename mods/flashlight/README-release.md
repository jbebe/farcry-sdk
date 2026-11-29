# Flashlight

A flashlight for Far Cry 2, made to feel like part of the game. There is no battery to manage, but
at night it gives you away.

- **Its own control**, Flashlight, on L by default and rebindable in Options > Controls.
- **A real light.** The engine's own spot light, the kind the vehicles' headlights use, sits at your
  head and follows where you look. It is the headlights' warm white, reaches 25 m and casts shadows.
- **Guards see it, with Combat Overhaul.** At night a guard looking your way sees it from up to
  60 m, and a guard you shine it on notices you even with his back turned. Without Difficulty
  Overhaul the guards ignore the light.
- **A switch click**, with the light coming up just after it.
- **A HUD icon** above the diamond counter, showing on or off. It shows with the rest of the HUD when
  you press R and fades out with it; switching the light changes it without bringing it up.

## Settings

In the **Mod Configuration** menu, and under `[Flashlight]` in `bin\fcse.ini`:

| Setting | Values | Default |
|---|---|---|
| Cone | Small, Medium, Large | Medium |
| Shadows | On / Off | On |

Both apply to a light that is already on.

## Requirements

- **FCSE 1.5.0 or later**, on Far Cry 2 1.03 (Steam or GOG).
- **JackAll 1.7.0 or the Vortex extension 0.6.0, or later**, to install it.

## Installing

This archive is a JackAll layer: `mods\` at its root is game data, `plugins\` is the FCSE plugin, and
both installers read that same shape.

- **Vortex** — with the Far Cry 2 extension installed, drop the zip in and enable it.
- **JackAll** — add the zip in the app, or from the command line:

```
jackall-cli mod build   --game "C:\Games\Far Cry 2" --layer flashlight.zip
jackall-cli mod restore --game "C:\Games\Far Cry 2"
```

`mod restore` is the uninstall, and removes the plugin too.

## Compatibility

- **Mods that change the controls** combine with it when they ship only the sections they change,
  the way this one does. One that ships `config\defaultusercontrols.xml` or
  `config\inputactionmapcommon.xml` whole still gets the Flashlight control, but loses its own changes
  to the Misc controls and the gameplay action map, and the installer says so.
- **Mods that change the HUD** combine with it the same way when they ship only the parts of
  `ui\localized\...\hud.mgb` they change. One that ships `hud.mgb` whole still gets the Flashlight
  icon, but loses its own changes to the main HUD page, the HUD's materials and its exported objects,
  and the installer says so.
