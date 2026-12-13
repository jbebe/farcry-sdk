# FCSE plugins

This folder is the whole plugin-facing surface of FCSE: [`fcse_api.h`](fcse_api.h) is the entire
ABI, it has no dependency on anything else in this tree, and copying that one file into your own
project is the whole setup. [`dunia/`](dunia/) beside it is optional: what is known of `Dunia.dll`
itself, compiled into each plugin that includes it (Dunia bindings, below). Below is what a player
does with the result.

## Installing plugins

Drop plugin `.dll` files directly in the game's `bin\plugins\` folder, then launch `FCSE.exe`
instead of `FarCry2.exe`. Nothing else to configure - every `.dll` there is loaded automatically on
the next launch. Lua mods live in that same folder and are found the same way, so installing a mod
is one instruction whichever language it is written in.

Check `bin\fcse.log` after launching to confirm what happened: which plugins were found and
loaded, what each one registered/hooked/patched, and whether anything conflicted with another
installed plugin (if two plugins both try to claim the same thing, the loser is named in the log,
not silently ignored).

## Configuring plugins

Plugins that expose settings get a group in `bin\fcse.ini`, named after the plugin and created on
the first launch after you install it. Edit values there (changes apply on the next launch), or
change them in-game from the Mod Configuration Menu under Options, which writes back to the same
file.

A row that's greyed out is one the plugin has locked - it still has a value, and you can still edit
it in `bin\fcse.ini`, but the menu won't let you change it while whatever locked it is in force. A
plugin can also keep a setting out of the menu altogether when it's a modder's knob rather than a
player's; those live in `bin\fcse.ini` only.

A plugin with no group simply doesn't have any settings to configure. Groups belonging to plugins
you've since removed are left alone rather than deleted, so uninstalling a plugin for a while
doesn't lose how you had it set up.

## Writing a plugin

See [`fcse_api.h`](fcse_api.h) for the full API (documented inline) and
[`../example_plugin/example_plugin.cpp`](../example_plugin/example_plugin.cpp) for a minimal
working one covering all four tiers of the API: overriding a named engine callback, detouring a
function, patching bytes directly, and registering a persistent setting. See
[`../README.md`](../README.md) for how the loader itself works and why the API is shaped the way it
is.

## Dunia bindings

`dunia/` holds what plugins know about `Dunia.dll`: its classes, functions, globals, field offsets,
vtable slots and enums, the types its compiler laid out (its `std::string`, its handles), the
helpers that read them, and a few generic ones every plugin can use (a seqlock, COM release). Headers only, in `namespace Dunia`, depending on `fcse_api.h` alone. A
plugin includes what it uses (`#include "dunia/entity.h"`) and compiles it in, so neither
`FCSE.exe` nor the API version changes with this folder.

`Dunia.dll` does not change, so nothing here does either:

- A fact goes in only once checked in Ghidra, named as the symbolized `FarCry2_server` names it, or
  as the `Dunia.dll` project does where the server has no such function.
- Once in, a fact is never edited, only added to. One found wrong anyway is corrected where it
  stands, and every plugin that includes it is rebuilt.
- An address the address library maps is bound by its Steam address, `FCSE::Uplay`:
  `python tools\FCSE\tools\addrlib\lookup.py <rva>` says, and it maps functions and the globals and
  vtables they touch. Anything else, such as an address inside a function, is an `FCSE::Pattern`
  over bytes none of our plugins hooks or patches, because FCSE scans live code.
- A class is offsets and typed accessors, not a padded struct, so what is still unknown is never
  guessed at.
- What changes stays in the plugin: hooks and patch sites, wrappers over FCSE's API, ids read from
  game data (sound ids, bone indices, archetype hashes), and anything with state or tuning.
- A binding a second plugin needs moves here rather than being copied.
