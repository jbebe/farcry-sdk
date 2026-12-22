# Vortex extension

Purpose: Far Cry 2 support in Vortex - install, order, deploy and purge mods, handing every archive build to JackAll's jackall-mi.
Stage: maintenance

## Features

- [done] Game discovery for Steam and GOG, and the modded-baseline check before the first build
- [done] Legacy patch.dat/patch.fat mods converted at install by mod import-legacy
- [done] FCSE loader installed to bin\
- [done] Mod layers with mods\ and plugins\ at the archive root - plugins mirrored into bin\plugins
- [done] Deploy builds patch.dat through mod build; purge restores the vanilla archives
- [done] Load order page - the bottom mod wins
- [done] Conflicts notification listing every change a mod lost
- [done] Warning naming two mods whose sound banks hold different records under one id; both installed - user: "I confirm the vortex run to work"
- [done] Fragment merging of every container JackAll splits - controls, .mgb, brains, fonts, depload, MOVE, strings
- [done] FCSE fetched from Nexus when a plugin mod needs it, warning icon in the FCSE column
- [done] FCSE made Play's default launcher
- [done] Asks before starting FarCry2.exe with plugin mods - cancelling shows "Failed to run tool" in Vortex 2.8
- [done] Game start waits for a running build
- [done] Bundled jackall-mi, or a local CLI build through JACKALL_MI
- [scrapped] Showing the discovered FCSE tool or primary tool on Vortex's Tools page - the user dropped it
- [done] Mods changing the pawn's state machines merge, through jackall-mi's JackAll 1.9.0 core (#81) - not run in Vortex
- [done] Shader files built into shadersobj.dat, restored on purge - unreleased; not run in Vortex

## To validate

- A Vortex deploy of a mod holding a shader: the toast names shadersobj.dat and the shader shows in game; purge puts the original back - nothing, not run in Vortex

## Approvals

- played: ead39b4b 2026-11-30 - Inventory Overhaul and Map Overhaul deployed together in Vortex
- page text: 319572b 2026-11-15 - "ok"
- page text: 4c12babf 2026-12-04 - after the Nexus page rewrites: "I approve it all"

## Checks

- simplify: 25026afa 2026-11-30 - since vortex-0.8.0; only CHANGELOG.md changed, no code to review

## Release order

## Collisions
