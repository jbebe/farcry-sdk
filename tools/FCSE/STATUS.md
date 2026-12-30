# FCSE

Purpose: Load DLL and Lua plugins into Far Cry 2 so mods change engine behaviour in Dunia.dll without shipping a patched copy of it.
Stage: maintenance

## Features

- [done] FCSE.exe launcher - FarCry2.exe's WinMain and its 12 stock debug handlers reimplemented
- [done] DLL plugins (FCSE_Load) and Lua scripts loaded from bin\plugins at any depth - a DLL without FCSE_Load is skipped before its DllMain runs
- [done] AddFunctionCB named callbacks with per-name ownership tracking
- [done] Hook and MidHook on safetyhook - hooks at one address stack since 1.3.0
- [done] Patch with overlap rejection between modules
- [done] Byte-pattern scan - sees other mods' hook jumps
- [done] Address library keyed by symbol - both v1.03 builds, Steam/Uplay and GOG/retail; retail 1.00 refused
- [done] Settings registry and bin\fcse.ini - checkbox, choice, slider and text
- [done] Mod Configuration Menu in Options - scrolls past 17 rows; disabled and hidden rows
- [done] Settings page layouts encoded by jackall-cli at build time and embedded in FCSE.exe
- [done] Entity data component CFCSEDataComponent, API v8 - Persist(entity) not tried in game
- [done] fcse.log and crash report - each fault reported once since 1.4.2
- [done] FCSE::Logf and FCSE::Crc32 header helpers
- [done] Black and white splash screen
- [done] Example plugin and example script, the same effects side by side
- [done] FATAL line for the fault that ends the game, from an unhandled-exception filter kept above the engine's through Dunia.dll's SetUnhandledExceptionFilter import and chained to it - a test plugin's crash logged FATAL and the game closed with exit code 0, GOG 2026-11-15
- [done] SetSetting, API v9: any plugin's setting set from text for this session, the file untouched - DevTools' setting set UFCP's field of view in game 2026-11-09
- [done] Messaging between plugins, API v10: a message on a named channel reaches every plugin listening, and the send says whether anyone heard - DO to DevTools in game, GOG 2026-11-11
- [done] FCSE.exe asks laptop drivers for the fast graphics card: the NvOptimusEnablement and AmdPowerXpressRequestHighPerformance exports - a player 2026-12-28: "Huge fps drop compared to the og exe", solved by picking the fast card by hand; both exports seen in the built exe with dumpbin, the game started with it under fc2drive; not run on a laptop with two cards
- [scrapped] Hand-rolled Mods page on CGameMenu - crashed; the page intercepts .mgb loads instead

## Approvals

- played: 29574de1 2026-11-30 - the plugins\ DLL check since fcse-1.5.0
- played: d1068d1 2026-11-15 - main menu, Mod Configuration Menu and exit with UFCP, GOG
- page text: ad0dd90 2026-11-15 - BBCode and short message read

## Checks

- simplify: 37817ae1 2026-12-30 - since fcse-1.5.1, read by the main session: two exported values, nothing to simplify; before it, 0dc78ee7 2026-11-26 - since fcse-1.5.0

## Release order

## Collisions
