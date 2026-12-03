---
title: FCSE
description: Introduce FCSE, the SKSE-style DLL plugin loader for Far Cry 2
---

# FCSE (Far Cry Script Extender)

Some engine behavior can't be reached through game assets at all. The Dunia engine is versatile,
but Ubisoft had to force some kind of abstract domain on top of it so that it doesn't become "the
next Unity or Unreal" — and that domain logic stayed compiled directly into `Dunia.dll`. Without
FCSE, the only way to change it is to ship your own patched copy of that file, which works for exactly
one mod at a time: two differently-patched copies of `Dunia.dll` can't coexist, so the moment two
mods both want to touch engine internals, one of them loses.

FCSE fixes that the way [SKSE](https://www.nexusmods.com/skyrimspecialedition/mods/30379) fixed the
equivalent problem for Skyrim: a separate launcher, `FCSE.exe`, that loads any number of
third-party plugin DLLs from `bin\plugins\` before the game engine spins up, giving each one a safe,
shared way to change engine behavior — without needing a shared pre-patched binary, and without one
mod's changes silently clobbering another's.

Source: [`tools/FCSE`](https://github.com/jbebe/farcry-sdk/tree/main/tools/FCSE) — see its
[README](https://github.com/jbebe/farcry-sdk/tree/main/tools/FCSE) for the full technical design
(exactly how it reimplements `FarCry2.exe`'s own `WinMain`, resolves `Dunia.dll`'s exports by name,
and orders plugin registration around a confirmed engine quirk) and
[`fcse_api.h`](https://github.com/jbebe/farcry-sdk/blob/main/tools/FCSE/include/fcse_api.h) for
the full plugin ABI, documented inline. For the underlying reverse-engineering this is built on,
see [Engine Internals](/docs/category/engine-internals) — particularly the [launcher
exe](/docs/engine-internals/launcher-exe) and [function registry](/docs/engine-internals/function-registry)
notes.

## What it can do

A plugin is a plain DLL, dropped into `bin\plugins\`, exporting one required function
(`FCSE_Load`) and one optional one (`FCSE_OnRegisterFunctions`). FCSE gives it three escalating
tools to change engine behavior with:

1. **Claim a named engine callback** (`AddFunctionCB`) — zero reverse-engineering required, and
   version-independent (it's a string key, resolved the same way on every build). Dunia's own code
   already calls out by name to a fixed set of hooks for real gameplay events — diamond pickups,
   malaria-curve progression, main-menu construction, loading-screen text, and more (see the
   [function-registry notes](/docs/engine-internals/function-registry) for the full surveyed list).
   A plugin can claim one of these names outright, or **override one of FCSE's own 12 stock
   handlers** — plugin registrations run before FCSE's own, specifically so this works.
2. **Detour a function** (`Hook`) — for engine internals with no existing named hook, backed by
   [safetyhook](https://github.com/cursey/safetyhook). Needs the plugin author to have found the
   target address themselves (e.g. via Ghidra against a specific confirmed `Dunia.dll` build) —
   FCSE hands back a working trampoline to call the original. `MidHook` does the same for a single
   instruction anywhere inside a function, handing the handler every register of that moment.
3. **Patch bytes directly** (`Patch`) — for small constant/branch-flip edits, applied live and
   in-process instead of to a shared file on disk. This is the direct successor to patching `Dunia.dll` on disk
   before launch — same idea, but any number of plugins can each apply their own
   edit without agreeing on one shared pre-patched binary.

Beyond those, a plugin can **keep its own values on game entities** (`EntityData`): a count on a
weapon, a flag on a car. They live in an entity component FCSE adds to the engine, so the game saves
them with the entity and restores them on load, and a mod can give an archetype starting values in
the entity library. The engine side is in
[FCSE's entity data ABI](/docs/engine-internals/fcse-entity-data-abi).

**Conflicts are loud, not silent.** Two plugins hooking the same function both run, the last loaded
first, and the log says which went ahead of which. A name or a byte edit can't be shared: there the
second claimant is rejected and both plugins' identities are logged, so a real conflict is always
visible and debuggable instead of turning into a hard-to-diagnose behavior change. Every run also
writes a single `bin\fcse.log`, tagged by source and timestamped to 100ns resolution, so tracing
exactly what happened (which plugins loaded, what each one claimed, what got rejected) never needs a
debugger.

See
[`example_plugin.cpp`](https://github.com/jbebe/farcry-sdk/blob/main/tools/FCSE/example_plugin/example_plugin.cpp)
for a small, complete plugin exercising all three tiers.

## Installing with Vortex

1. Click **Mod Manager Download** on [FCSE's Nexus page](https://www.nexusmods.com/farcry2/mods/368).
   With the Far Cry 2 extension, Vortex installs it and turns it on.
2. Start the game with Vortex's **Play** button, which starts it through FCSE.

A mod that needs FCSE offers to get it when you install the mod.

## Installing with JackAll

[Installing mods with JackAll](/jackall/installing-mods#fcse-and-plugins) covers FCSE and the mods
whose plugins JackAll deploys for you, step by step.

## Installing manually

0. Download the latest FCSE version from here: [nexusmods.com](https://www.nexusmods.com/farcry2/mods/368)
1. Copy `FCSE.exe` into the game's `bin\` folder, next to the existing `FarCry2.exe` — that file is
   left completely untouched; `FCSE.exe` is an additional way to launch the game, not a
   replacement.
2. Drop plugin `.dll` files into `bin\plugins\` (created automatically on first run if it doesn't
   exist yet).
3. Launch `FCSE.exe` instead of `FarCry2.exe`.

## How it starts the game

`FarCry2.exe`'s `WinMain` is, in full:

```cpp
RegisterGameFunctionProvider(&RegisterDebugCommands);
RunGame(hInstance, cmdLine);
```

Both are plain exports of `Dunia.dll`, so nothing meaningful is bound into the launcher. `FCSE.exe`
reimplements that entry point, resolves the three exports it needs and loads plugins in between,
before any engine code beyond `Dunia.dll`'s own `DllMain` and CRT init has run: the earliest point at
which a plugin can install a hook knowing nothing it cares about has happened yet.

It also reimplements all 12 of `RegisterDebugCommands`' handlers byte for byte, so nothing regresses
against the stock launcher; several of them are live gameplay hooks (diamond pickups, malaria
progression, main menu construction). The two that depend on constants in `FarCry2.exe`'s data
section read them out of the real executable at startup. Plugins register before the stock handlers,
and the engine's registry is first claimant wins, so a plugin can take over one of the 12 stock names.

`FCSE.exe` is linked `/LARGEADDRESSAWARE`, which `FarCry2.exe` is not on either build, so a game
started through FCSE has the full 4 GB of user address space on 64-bit Windows instead of 2 GB.

## One address, two builds

Patch 1.03 shipped as two separately compiled builds of the engine on PC, Steam's (Uplay) and GOG's
(Retail). The same function sits at a different address in each, and the offset between them is not
one number but thousands: no arithmetic turns one address into the other.

FCSE ships the mapping: 89,353 functions and globals paired between the two builds, delta encoded to
about 230 KB inside `FCSE.exe`. You say which build you read an address from, and get the live address
of the same code in whichever build is running:

```cpp
// C++ - typed, resolved on first use, cached
FCSE::Relocation<void(__thiscall*)(void*)> BeginPageRendering{ FCSE::Uplay (0x005FA9C0) };
FCSE::Relocation<void(__thiscall*)(void*)> SameFunction      { FCSE::Retail(0x005ED140) };
```

```lua
-- Lua - the same two addresses
local BeginPageRendering = fcse.uplay(0x005FA9C0)   -- read off Steam's Dunia.dll
local same_function      = fcse.retail(0x005ED140)  -- ...or GOG's
```

Either line is right on either build, so you only need the copy of the game you own. An address with
no counterpart on the running build comes back null rather than as a plausible wrong pointer, so a
feature can switch itself off. `Uplay` and `Retail` are distinct C++ types, so the two can't be
swapped by accident.

The mapping is generated from both DLLs by a pipeline built on Ghidra's function hashers and BSim,
stage by stage in descending order of certainty, dropping anything that fails a structural check. It
is checked against two ground truths it was not built from: export names, and string literals that
must come out identical wherever the data mapping pairs two addresses.

**Byte patterns** are the other half. `FCSE::Pattern("8B 41 04 8B 40 4C C3")`, `api->FindPattern` and
Lua's `fcse.mem.scan` are the same scanner. It searches `.text` only, found from the module's PE
headers, and a pattern that matches in more than one place returns nothing, with the match count, so
you can tighten it. The table is exact but knows only the two builds it was made from; a pattern is
unverified but works on any build whose code still looks the same. Trying the table first and falling
back to a pattern is a reasonable thing for a plugin to do.

## Writing a plugin in Lua

Lua is the quickest route and enough for most plugins: a text editor and one file.

```lua
local fcse = require 'fcse'

fcse.log('hello from Lua')

fcse.setting{ name = 'Enabled', default = true,
              on_changed = function(value) enabled = value end }

fcse.on('update', function(dt)
  -- runs every frame, dt is the engine's own frame delta in seconds
end)
```

Save it as `bin\plugins\my_mod.lua` and launch; there is no build step. A plugin of several files is a
folder with a `main.lua` in it (`bin\plugins\my_mod\main.lua`), and the files beside that `main.lua`
are libraries to `require`. Both forms are found at any depth under `plugins\`. The dialect is Lua
5.1 (LuaJIT), unrelated to the Lua 4.1 interpreter inside `Dunia.dll`.

The API is built on LuaJIT's FFI:

- **Memory**: `fcse.mem.read_u32/f32/ptr/string/bytes` and their `write_` counterparts. Writes go
  through FCSE's patch manager, which handles `VirtualProtect`, logs the change against your script,
  and refuses it if another script already claimed those bytes.
- **Addresses**: `fcse.uplay(rva)` and `fcse.retail(rva)`, the address library above. `fcse.base`,
  `fcse.size`, `fcse.rva(offset)` and `fcse.to_rva(address)` are the raw arithmetic underneath;
  `rva()` is the load base plus your number, right on only one of the two builds.
- **Signature scanning**: `fcse.mem.scan('8B 44 24 ?? 85 C0')` and `scan_all`, over `Dunia.dll`'s
  `.text`. Run `scan_all` first: a pattern with several hits is not the anchor it looks like.
- **Calling engine functions**: `fcse.fn('void(__thiscall*)(void*, int)', fcse.uplay(0x59F210))`
  gives you a callable. Engine methods are `__thiscall`, and the signature has to say so.
- **Detouring**: `fcse.hook(address, signature, handler)` returns a callable trampoline to the
  original, with safetyhook underneath.
- **Named callbacks**: `fcse.command('toRed', handler)` claims one of Dunia's own registry slots by
  name, with no address at all.
- **Settings**: `fcse.setting{...}` becomes a line in `fcse.ini` and a row in the in-game menu.
- **Events**: `load` (before any engine code runs; hook and patch here), `register_functions` (the
  only time to call `fcse.command`) and `update` (once per frame, from `CXGame::Update`, with the real
  frame delta).
- **Debugging**: `fcse.log(...)` takes print's arguments, and `fcse.hex(address, count)` dumps bytes
  with an ASCII column into the log.

A script that throws is named in a traceback, and one that keeps failing is dropped. Lua scripts have
no entity data yet.

C++ is for anything Lua can't reach. The **fcse-example-plugin** download on Nexus is a complete,
commented plugin: source, header and a compiled DLL, built against `fcse_api.h`, the only header a
plugin needs. The header is pure C, so a plugin doesn't have to match FCSE's toolchain or the
game's. The **fcse-example-script** download is the same mod in Lua: two toggleable rendering
effects, one hooked on an engine method and one claiming a named callback, each with a row in the
menu.

## Settings and the plugin menu

A plugin declares its settings, each a name, a type, a default and a callback, and FCSE owns the
stored value from there:

```cpp
static const FCSE_Setting settings[] = {
    {"Shake the UI",  FCSE_CHECKBOX(false), &OnShakeChanged, NULL},
    {"Log verbosity", FCSE_CHOICE(1),       &OnChanged, NULL, kVerbosity, 3},
    {"Draw distance", FCSE_SLIDER(5),       &OnChanged, NULL, NULL, 0, 0, 10},
    {"Server name",   FCSE_TEXT(),          &OnChanged, NULL, NULL, 0, 0, 0, "kilimanjaro", 24},
};
api->RegisterSettings("my_mod", settings, 4);
```

which writes, and reads back:

```ini
[my_mod]
Shake the UI = false
Log verbosity = Normal
Draw distance = 5
Server name = kilimanjaro
```

Checkbox, Choice, Slider and Text each render as the control the game's own settings pages use; the
Lua API has booleans only. The callback is the only channel: it fires once during registration,
before any engine code runs, with the stored value or the default, and again after every change in
game. The engine side is in [FCSE's settings page ABI](/docs/engine-internals/fcse-settings-page-abi).

## Logs and crashes

Every run rewrites `bin\fcse.log`. Loader and plugin lines go through one writer, timestamped at
100 ns, and every run names the build and the mapping version, so a bug report says which build it
came from:

```
[2026-07-27 06:04:03.12341234][fcse] build detection: Far Cry 2 v1.03 (Steam / Ubisoft Connect)
[2026-07-27 06:04:03.12341235][fcse] address library: mapping v1.0, 89353 addresses for fc2_103_uplay
[2026-07-27 06:04:03.12341236][example_plugin] example_plugin loaded
```

A crash handler installed before anything else runs logs the faulting instruction as `module+RVA`,
which pastes into Ghidra or IDA, with the registers and a scanned return address chain. It only
observes: it logs and hands the exception on, so it neither hides a crash nor changes the game's own
handling. The fault nothing caught gets a `FATAL:` line.
