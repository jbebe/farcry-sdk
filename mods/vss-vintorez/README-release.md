# VSS Vintorez

Replaces the single-player **Dart Rifle** with a VSS Vintorez: the VSS's mesh on the Dragunov's
skeleton and animation set, semi-automatic, a ten-round magazine off the sniper ammo pool, and the
Dragunov's jam and break behaviour in place of a weapon that never failed.

The mesh, the textures, the icons, the name in all eleven languages, the shot sound and the reload
all ship with it. It hits as hard as the MAC-10, light for a rifle, and any body hit still downs a
soldier — a stealth weapon rather than a battle rifle.

## Requirements

- **JackAll 1.10.0 or the Vortex extension 0.8.1, or later**, to install it. Older versions can't
  merge the reload's animations.

## Installing

This archive is a JackAll layer: `mods\` at its root is game content, and both installers read that
same shape.

- **Vortex** — with the Far Cry 2 extension installed, drop the zip in and enable it.
- **JackAll** — add the zip in the app, or from the command line:

```
jackall-cli mod build   --game "C:\Games\Far Cry 2" --layer vss-vintorez.zip
jackall-cli mod restore --game "C:\Games\Far Cry 2"
```

`mod restore` is the uninstall.

**Buy the weapon again after installing.** A weapon already in your inventory keeps the archetype it
was acquired with, so a save that already holds a Dart Rifle shows the new model on the old
behaviour.

**With Aiming Overhaul 1.1.0 or later, load the VSS after it.** Both set how the Dart Rifle's scope is drawn, and
whichever loads later wins; the VSS's PSO-1 should win over the Dart Rifle's hunting scope.

**With Sound Overhaul, load the VSS after it too.** Both ship the Dart Rifle's shot sound, and the later one is heard.

## Known limitations

- A dropped VSS in multiplayer has no barrel — the multiplayer pickup was deliberately skipped.

## How it was made

The whole procedure is written up, so you can do this to any other weapon:
<https://jbebe.github.io/farcry-sdk/docs/modding/replacing-a-weapon>

## Credit

This work is based on **"VSS «Винторез»"**
(https://sketchfab.com/3d-models/vss-b1ef04a89cd44300b082d952fea94957)
by **Zol4ik** (https://sketchfab.com/Zol4ik) licensed under
**CC-BY-4.0** (http://creativecommons.org/licenses/by/4.0/).
