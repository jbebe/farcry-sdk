# FCSE (Far Cry Script Extender)

An SKSE-style DLL plugin loader for Far Cry 2. Some engine behavior only lives in `Dunia.dll`
itself, and until now the only way to change it was to ship your own patched copy of that DLL -
which works for exactly one mod at a time, since two patched copies can't coexist.

This README is for people building/maintaining the loader itself. If you just want to write a
plugin, see [`include/fcse_api.h`](include/fcse_api.h) (the full ABI, documented inline) and
[`example_plugin/example_plugin.cpp`](example_plugin/example_plugin.cpp) - a working mod that adds
two toggleable rendering effects (shake the UI, and render it red-channel-only) and keeps a draw
count on every weapon. [`example_script/example_script.lua`](example_script/example_script.lua) is
the two effects in Lua; the two are written to be read side by side.
If you just want to install plugins into the game, see [`include/README.md`](include/README.md).

## How it works

Ships as a separate exe, `FCSE.exe`, dropped into the game's `bin\` folder next to the untouched
`FarCry2.exe`. Reimplements `FarCry2.exe`'s own `WinMain` - which is, in its entirety,

```c
RegisterGameFunctionProvider(&RegisterDebugCommands);
RunGame(hInstance, cmdLine);
```

(see [`docs/docs/engine-internals/launcher-exe.md`](../../docs/docs/engine-internals/launcher-exe.md))
- both calls resolve to plain **exports of `Dunia.dll`**, not anything statically bound into the
exe. `AddFunctionCB` (also a `Dunia.dll` export) is the third piece: the function-registry insert
that `RegisterDebugCommands` calls 15 times. All three are resolved by name via `GetProcAddress`
(`src/engine/dunia_api.cpp`) - confirmed live against the Steam v1.03 build's export table
(`RegisterGameFunctionProvider`/`AddFunctionCB` are plain undecorated C exports; `RunGame` needs
its mangled name, `?RunGame@@YA_NPAUHINSTANCE__@@PBD@Z`) - so, unlike
[`tools/misc/modpatcher`](../misc/modpatcher), this loader has **no hardcoded-RVA dependency on a
specific `Dunia.dll` build**. Only plugins that choose to hook/patch internals need their own
version gate (`FCSE_PluginAPI::duniaSize` is provided for exactly that).

### Source layout

Grouped by what a file talks to.

| Folder | What lives there |
| --- | --- |
| `src/` | The entry point (`main.cpp`), and the pieces everything uses: `log`, `loader_paths`, `crash_log`, `caller_identity`, `ini_file` |
| `src/util/` | Leaf Win32 helpers with no FCSE state - string conversion, directory walking, PE headers, embedded resources, the SEH guards and the member-pointer cast |
| `src/engine/` | Anything that reaches into the running game: `dunia_api`, `build_id`, `address_library`, `debug_commands`, `entity_data_component` and its store, `splash` |
| `src/api/` | What plugins and scripts both call: `plugin_api` (the struct they receive), `plugin_loader`, `hook`, `patch`, `function_registry`, `pattern_scan`, `settings_registry`, `entity_data` |
| `src/ui/` | FCSE's own settings page - see below |
| `src/lua/` | The script host: `lua_host`, `lua_api`, `tick_source`, and `runtime/fcse.lua` |

The settings page is the one part big enough to need its own map. `ui/fcse_page` builds the page
and owns its state, `ui/page_rows` builds rows and reads their values back, `ui/page_slots`
resolves and binds the layout's cells, `ui/page_vtable` carries the class-vtable overrides, and
`ui/page_internal.h` is what those four share. `ui/engine_page_abi.h` holds the engine offsets and
call shapes they compile against; the reasoning behind every one of them is in
[`docs/docs/engine-internals/fcse-settings-page-abi.md`](../../docs/docs/engine-internals/fcse-settings-page-abi.md).

`fcse_core` (see `CMakeLists.txt`) is the subset that means something without a live `Dunia.dll`.
The test suites link it rather than recompiling sources, so anything moved into it becomes
testable.

### Startup sequence (`src/main.cpp`)

1. Resolve `Dunia.dll` next to the loader, `GetProcAddress` the 3 exports above
   (`src/engine/dunia_api.cpp`).
2. Read `bin\fcse.ini` into memory (`src/api/settings_registry.cpp`). Must happen before any plugin
   loads: registration resolves each setting against this file and calls the plugin back with the
   result, so the file has to be there first. A missing file is the normal first-run case.
3. Build the `FCSE_PluginAPI` struct (`src/api/plugin_api.cpp`) and load every `*.dll` in
   `bin\plugins\` (`src/api/plugin_loader.cpp`), calling each one's required `FCSE_Load` export. A
   DLL without it is skipped before any of its code runs, `DllMain` included. This is the earliest
   safe point for a plugin to install `Hook()`/`Patch()` calls - nothing in `Dunia.dll`
   beyond its own `DllMain`/CRT init has run yet, and it's where plugins declare their settings.
4. Write `bin\fcse.ini` back if anything changed. Every plugin has now declared what it has, so
   one write completes the file - a first run leaves a fully hand-editable config without the
   player ever opening the in-game menu.
5. `RegisterGameFunctionProvider(&DebugCommands::Provider)` - `Provider()` is the callback
   `Dunia.dll` invokes later, from inside `RunGame`, once `InitDuniaEngine` has succeeded (the only
   point at which `Dunia.dll`'s function registry is guaranteed constructed). It runs, **in this
   order**:
   a. the registration of FCSE's own entity component (see [Entity data](#entity-data)), so it is
      in the engine's factory before any plugin can use it and before any world loads, then
   b. every loaded plugin's optional `FCSE_OnRegisterFunctions` export, then
   c. this loader's own reimplementation of the 12 stock handlers.

   The order matters: `FunctionRegistry_Insert` (confirmed via live decompile, `0x10299430`) is a
   find-first insert - the *first* registrant for a name wins, a second registration of an
   already-claimed name is a **silent no-op** inside `Dunia.dll` itself. Running plugins first is
   what lets a plugin override one of the 12 stock names (e.g. change `AddDiamond`'s effect) -
   registering stock handlers first would make that impossible.
6. `RunGame(hInstance, cmdLine)` - the game proceeds normally from here.

### Reimplementing the 12 stock handlers (`src/engine/debug_commands.cpp`)

`RegisterDebugCommands` isn't a config table, it's a callback registry bootstrap - and
[`docs/docs/engine-internals/function-registry.md`](../../docs/docs/engine-internals/function-registry.md)
confirms several of its 12 handlers are live gameplay hooks (diamond pickups, malaria progression,
main-menu construction, loading-screen text), not just QA stubs. `FCSE.exe` reproduces all 12
byte-for-byte so nothing regresses versus the stock exe. Two of them (`MalariaCurve`,
`PlayerSPFinalize`) use constants from `FarCry2.exe`'s data section, `60.0f` and `1.0f`, the same in
the GOG and Steam launchers.

## The plugin API - four tiers

See `include/fcse_api.h` for the authoritative, documented ABI. Summary, from "no RE required" to
"full control":

1. **`AddFunctionCB(fn, name)`** - claim one of `Dunia.dll`'s named callback slots. Zero address
   knowledge needed, and version-independent (it's a string key). `function-registry.md` already
   documents ~17 real gameplay call sites reachable this way.
2. **`Hook(target, detour, &original)`** - safetyhook-backed function detouring, for internals with
   no existing named-callback seam. `target` is an address you found via your own Ghidra work, named
   through `ResolveFrom`/`FCSE::Relocation` so it stays correct on both shipped builds - as
   `example_plugin` does for `magma::CRenderNomadImpl::BeginPageRendering`. Any other module's
   exports work too. **`MidHook(target, handler)`** is the same tier one level down: it hooks a
   single instruction anywhere inside a function and hands the handler every register of that
   moment, to read or rewrite.
3. **`Patch(address, data, size)`** - direct byte patching (`VirtualProtect` → `memcpy` → restore →
   `FlushInstructionCache`), for the same kind of small constant/branch-flip edit
   a patch to `Dunia.dll` on disk makes - this applies it live, in-process, so any number of plugins can
   each patch their own byte ranges without needing one shared pre-patched file.
4. **`RegisterSettings(pluginName, settings, count)`** - persistent, player-editable settings, both
   in `bin\fcse.ini` and as rows in the in-game Mod Configuration Menu. Zero address knowledge
   needed. See below.

Alongside the tiers, **`EntityData`** keeps a plugin's own values on game entities, loaded from the
entity library and carried through savegames - see [Entity data](#entity-data). **`Listen`** and
**`Send`** let plugins talk to each other on named channels - see [Messaging](#messaging).

### Settings and `bin\fcse.ini`

A plugin declares what it has - a name, a type, a default, and a callback - and FCSE owns the stored
value from there. Registration is valid from `FCSE_Load`:

```c
static const char* const kVerbosity[] = {"Quiet", "Normal", "Verbose"};

static const FCSE_Setting settings[] = {
    {"Shake the UI",  FCSE_CHECKBOX(false), &OnShakeChanged, NULL},
    {"Log verbosity", FCSE_CHOICE(1),       &OnChanged, NULL, kVerbosity, 3},
    {"Draw distance", FCSE_SLIDER(5),       &OnChanged, NULL, NULL, 0, 0, 10},
    {"Server name",   FCSE_TEXT(),          &OnChanged, NULL, NULL, 0, 0, 0, "kilimanjaro", 24},
};
api->RegisterSettings("my_mod", settings, 4);
```

Which produces, and thereafter reads back from, a group named after the plugin:

```ini
[my_mod]
Shake the UI = false
Log verbosity = Normal
Draw distance = 5
Server name = kilimanjaro
```

(`example_plugin` itself registers two checkboxes, so its real group is smaller than this - the
four types are shown together here because this is the reference for them.)

Four types, each rendering as the control the game's own settings pages use, so a mod's page looks
like a stock one:

| Type | Control | Serialized as |
|---|---|---|
| `Checkbox` | a YES/NO spinner | `true` / `false` |
| `Choice` | a `< value >` spinner over `choices` | the chosen **label**, so the file stays readable; an index is accepted on read |
| `Slider` | a draggable slider over `[minValue, maxValue]` | the integer |
| `Text` | a row showing the value; activating it opens the game's own modal text prompt | the raw string |

Everything after `userdata` in `FCSE_Setting` is per-type configuration, ignored by the types that
do not use it - which is why a `Checkbox` never has to mention any of it. A `Choice` needs at least
two labels and a `Slider` needs `minValue < maxValue`, or the setting is rejected and logged; a
default that is merely out of range is clamped rather than costing the plugin its row.

Three properties worth knowing:

- **The callback is the only channel.** It fires once from inside `RegisterSettings` - synchronously,
  before that call returns, and therefore before any `Dunia.dll` engine code runs - carrying
  whatever the file held (or the declared default if it held nothing usable). It fires again after
  every in-game toggle. A plugin never needs a separate "read my config" step, and never holds a
  pointer into FCSE's storage.
- **A plugin that registers nothing gets no group** in the file - there is nothing to toggle, so
  nothing is written. It still appears in the in-game menu, marked `(no settings)`: that page lists
  what actually loaded, so it answers "which mods do I have?" as well as "what can I change?".
  Lua scripts reach the page through their settings group rather than through the loaded-module
  list, so a script appears once it registers at least one setting - unlike a DLL, one that
  registers nothing is not listed.
- **Groups for plugins you no longer have installed are kept, not deleted.** The file is the union
  of every plugin that has ever run, but a given launch only sees what's installed now; `src/ini_file.cpp`
  is order- and comment-preserving specifically so uninstalling a plugin for one session doesn't
  discard its settings. `tests/ini_file_tests.cpp` covers that, plus the load/save fixed point (the
  whole file is rewritten on every toggle, so anything the writer synthesises and the reader keeps
  would otherwise accumulate without bound).

This replaced a `bool*`-based API in `FCSE_API_VERSION` 3. The inversion is what made persistence
possible at all: the old version only knew *where* a plugin's bool lived, never what it meant or
what to call it in a file, so it could never write one back. `FCSE_API_VERSION` 4 added the three
types beyond `Checkbox`, which grew `FCSE_Setting` - so a plugin built against 3 must be rebuilt.
`FCSE_API_VERSION` 6 appended `MidHook` (and moved detouring from MinHook to safetyhook
underneath), so a plugin built against 5 must be rebuilt too. `FCSE_API_VERSION` 7 appended
`FCSE_Setting::flags`: `FCSE_SettingFlag_Disabled` draws the row greyed out and unselectable, and
`FCSE_SettingFlag_Hidden` keeps it off the page entirely. Both leave the value in `fcse.ini` and
still deliver it through `onChanged` - they change the menu and nothing else. Prefer `Disabled`
where either would do, since a row the player can see but not change says something is holding it.

`FCSE_API_VERSION` 9 appended `SetSetting`, which sets any plugin's setting from its text, as the file
spells it, for this session only: the owner's `onChanged` fires and `fcse.ini` keeps its value. DevTools'
remote control uses it to switch a mod's features for a test. A plugin built against 8 must be rebuilt.

### Entity data

`api->EntityData` lets a plugin keep values of its own on a game entity - the gun in the player's
hands, a car, an NPC. The values live in an entity component FCSE registers with the engine,
`CFCSEDataComponent`, so the engine handles them as it handles its own properties: it loads them
from the entity's archetype, saves the ones a plugin sets with the entity, and restores them when the
save is loaded.

```c
const FCSE_EntityDataAPI* data = api->EntityData;
void* entity = data->EntityOf(weapon);           // any component -> its CEntity
int32_t kills = 0;
data->GetInt(entity, "MyMod.Kills", &kills);     // false if absent
data->SetInt(entity, "MyMod.Kills", kills + 1);  // adds the component if the entity has none
```

Values are `int32_t`, `float` or strings, under keys whose CRC-32 is what is stored - the engine's
own name hash, which C++ plugins also get as `FCSE::Crc32` in `fcse_api.h`. All plugins share an
entity's keys, so prefix yours. Call from the game thread, with an entity the engine handed
you this frame.

A mod can also author values in data, in the archetype's `Components` in an entity-library fragment
of a JackAll layer - the example plugin's test gave the Makarov a nickname this way:

```xml
<object type="CFCSEDataComponent">
  <object type="example_plugin.Nickname">
    <value name="String" type="String">Old Faithful</value>
  </object>
</object>
```

Each key is a child named after it, holding one `Int` (`Int32`), `Float` or `String` value. A value
set at runtime overrides the authored one and is the only one saved, so a later data edit still
reaches entities in an old save; `Remove` drops the runtime value again. A value is saved only if its
entity is - the player's weapons are, an untouched prop is not - and `Persist(entity)` asks the
engine to keep an entity as it does the ones it carries between worlds. That last call has not been
tried in game yet.

Without FCSE, data and saves naming the component still load: the engine skips a component class it
does not know, so only these values are lost. The engine side is in
[`docs/docs/engine-internals/fcse-entity-data-abi.md`](../../docs/docs/engine-internals/fcse-entity-data-abi.md).
Lua scripts have no entity data yet.

`FCSE_API_VERSION` 8 appended `EntityData`, so a plugin built against 7 must be rebuilt.

### Messaging

A plugin listens on a channel, a name it agrees on with the plugins that send there, and from then
on every message sent on it reaches the plugin's callback, with the bytes sent and the sender's
module name - resolved by FCSE, as a log line's tag is, so a sender cannot name itself wrongly.
`FCSE::Sendf(channel, format, ...)` sends a line formatted as `FCSE::Logf` formats it, with its
terminating NUL, and logs it instead when nobody heard it:

```cpp
void OnCombat(const char* sender, const void* data, size_t size, void* userdata) {
    // data is the NUL-terminated line `sender` sent
}

api->Listen("combat", &OnCombat, nullptr);   // from FCSE_Load on

FCSE::Sendf("combat", "soldier %08X suppressed", id);
```

`Send` calls every listener on the sending thread, in the order they listened, before it returns how
many there were, so a sender can tell when nobody heard. Both calls work from any thread, a listener
included; a listener is never removed. FCSE gives no channel a meaning: the plugin that listens on
one documents what it takes, as DevTools' README does for `combat`.

Lua scripts have no messaging yet. `FCSE_API_VERSION` 10 appended `Listen` and `Send`.

### Conflict handling

Two plugins can legitimately target the same name/address. Hooks stack, because two detours on one
function can both be honoured. A name or a byte edit cannot be shared, so for those **FCSE tracks
per-resource ownership and rejects the second claimant**, logging both plugin names - loud and
debuggable instead of silently misbehaving:

- `AddFunctionCB`: `src/api/function_registry.cpp` tracks name → owning module, independent of (and
  in addition to) `Dunia.dll`'s own silent no-op.
- `Hook`/`MidHook`: `src/api/hook.cpp` tracks the byte range each hook displaced → owning module.
  A new hook at an existing hook's start stacks on it and runs first - the log line names the hook
  it went ahead of. One whose jump would land anywhere else in those bytes is rejected.
- `Patch`: `src/api/patch.cpp` tracks claimed `(address, size)` ranges; a new claim overlapping a
  *different* module's existing claim is rejected. Overlap with your own earlier claim is fine.

In every case, "which module is calling" is resolved automatically via
`GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, _ReturnAddress(), ...)`
(`src/caller_identity.cpp`) - no plugin ever passes its own identity into an API call, so it can't
get the tag wrong, and this loader's own stock registrations (tagged `FCSE`, since the call site is
inside `FCSE.exe`'s own module) go through the exact same conflict-tracking as any plugin.

### Logging

Every run (over)writes `bin\fcse.log`. Every line - whether from the loader itself or from a
plugin via `FCSE_PluginAPI::Log` - goes through the one writer in `src/log.cpp`, so the format can
never drift between the two sources:

```
[2026-07-27 06:04:03.12341234][fcse] Dunia.dll resolved, base=0x10000000 size=20183176 bytes
[2026-07-27 06:04:03.12341235][example_plugin] example_plugin loaded
```

Timestamps are local time at Windows' native 100ns `FILETIME` resolution (via
`GetSystemTimePreciseAsFileTime`), formatted as 8 fractional digits (7 real + 1 padding zero) - fine
enough to disambiguate lines from the loader and multiple plugins landing within the same
millisecond, which plain millisecond timestamps aren't.

A C++ plugin formats a line printf-style with `FCSE::Logf`, from the convenience layer at the bottom
of `include/fcse_api.h`, once `FCSE::Bind` has run. It writes through `Log`, so the line is tagged
with the plugin like any other, and one longer than 1023 characters is cut short and ends in `...`.

## Building

Requires the `x86-debug` or `x86-release` CMake preset - **never `x64-*`**: Far Cry 2 is a 32-bit
process, and neither `FCSE.exe` nor a plugin DLL built for it can load as 64-bit.

```
.\build.ps1            # release (default), build only
.\build.ps1 -Config debug
.\build.ps1 -Tests     # also run ctest
.\build.ps1 -Zip       # also package out\fcse-release.zip + out\fcse-plugins-release.zip
.\build.ps1 -Install "C:\Games\Far Cry 2\bin"   # also copy FCSE.exe into the game
```

Same `vswhere`/`vcvarsall.bat x86` dance as `tools/misc/modpatcher/build.ps1`. Builds `FCSE.exe`
plus `example_plugin.dll`. Tests are opt-in via `-Tests`; run them through `build.ps1` rather than
calling `ctest` directly - like `cmake`, it only resolves from the developer environment this
script sets up. `tests/` is a GoogleTest suite plus a Lua one - see `tests/CMakeLists.txt`;
GoogleTest is fetched at configure time exactly like safetyhook and LuaJIT, so there is nothing to
install for it.

The [.NET SDK](https://dotnet.microsoft.com/download) is a build prerequisite alongside the MSVC
toolchain: the settings-page layouts are built from `assets/*.mgb.xml` by `tools/JackAll`'s CLI as
part of the CMake build (`jackall mgb verify`, then `mgb encode`), so this project owns no second
implementation of the `.mgb` format and no binary layout is committed. Configure fails with a
message naming this if `dotnet` isn't on `PATH`.

`.\verify_build.ps1 [-Config debug]` checks the two properties of a built `FCSE.exe` that fail
*silently* - the static CRT and the embedded layouts/Lua runtime, marked below under
[Verification](#verification). Both it and `build.ps1 -Tests` run in both configurations on every
push and pull request touching `tools/FCSE` or `tools/JackAll`
(`.github/workflows/fcse-ci.yml`), and again before a release is packaged.

`-Zip` packages two archives - the loader and the examples separately, so installing FCSE doesn't
also install a plugin, the same split the GitHub release workflow
(`.github/workflows/fcse-release.yml`) ships. The contents of each extract straight into the game's
`bin\`:

```
out\fcse-{Config}.zip          FCSE.exe
out\fcse-plugins-{Config}.zip  plugins\example_plugin.dll
                               plugins\example_script.lua
```

FCSE's settings-page layout isn't in that list because it's *inside* `FCSE.exe`: both `.mgb`
variants are embedded as `RCDATA` resources at build time (`assets/fcse.rc.in`, wired up in
`CMakeLists.txt`), so installing the loader is copying one file and there's no second file to
forget, mismatch, or lose.

## Installing

1. Build produces `FCSE.exe` (see the build output directory for the preset you used).
2. Copy it into the game's `bin\` folder, next to the existing `FarCry2.exe` - leave that file
   alone, `FCSE.exe` is a separate, additional way to launch the game, not a replacement.
3. Drop plugin DLLs into `bin\plugins\` (created automatically on first run if missing).
4. Launch `FCSE.exe` instead of `FarCry2.exe`. Check `bin\fcse.log` to confirm `Dunia.dll` resolved,
   which plugins loaded, and whether anything was rejected as a conflict.

## Verification

- `cmake --preset x86-release` + build succeeds, produces a genuinely 32-bit `FCSE.exe` with
  `/LARGEADDRESSAWARE` set - confirm via `dumpbin /headers` showing
  `Application can handle large (>2GB) addresses`.
- *(automated - `.\verify_build.ps1`)* `dumpbin /dependents` on `FCSE.exe` lists **only
  `KERNEL32.dll` and `USER32.dll`**. Anything starting `MSVCP`/`VCRUNTIME`/`api-ms-win-crt-` means
  the static-CRT setting silently stopped applying, and players without the matching Visual C++
  redistributable would get a missing-DLL box before a single line of FCSE runs - no `fcse.log`,
  nothing to diagnose from. See the `CMP0091` note in `CMakeLists.txt` for the failure mode that
  produces exactly that.
- *(automated - `.\verify_build.ps1`)* Both `.mgb` variants and the Lua runtime are really embedded:
  `FindResourceW(exe, L"FCSE_MGB", RT_RCDATA)` and `FCSE_MGB_WIDESCREEN` return blobs
  byte-identical to the `.mgb`s the build encoded into `<build-dir>/assets/`. A `.rc` added to a
  project without `enable_language(RC)` is skipped silently, so a build with no settings page in it
  looks perfectly healthy until the game runs.
- Without the real game present: point `FCSE.exe` at a folder with no `Dunia.dll` and confirm it
  logs a clear failure (`fcse.log`) and shows a message box instead of crashing.
- *(automated - CI)* `.\build.ps1 -Tests` runs `tests/` via `ctest`: the config file's reader/writer
  (`ini_file_tests.cpp`), the address-library decoder against the table that ships
  (`address_library_tests.cpp`), the byte-pattern compiler and search (`pattern_scan_tests.cpp`),
  hook stacking and teardown (`hook_tests.cpp`), and the script API in this build's own LuaJIT
  (`lua_runtime_tests.lua`). None of them needs the game or `Dunia.dll`.
- Drop `example_plugin.dll` alone into `bin\plugins\`: `fcse.log` should show it discovered, loaded,
  the running build and mapping version, its hook on
  `magma::CRenderNomadImpl::BeginPageRendering` installed at a named address, and (later, from
  inside `Provider()`) its `toRed` registration accepted.
- Settings round trip: with `example_plugin.dll` installed, a first launch should create
  `bin\fcse.ini` containing an `[example_plugin]` group. Toggle "Shake the UI" in the Mod
  Configuration Menu, confirm the row's `[ON]`/`[OFF]` flips on the spot, the menu around it starts
  jittering immediately, and the file updates; then relaunch and confirm `fcse.log` shows
  `example_plugin: UI shake is ON` during load - i.e. the value came back from the file before the
  game started, not from the plugin's own default.
- Same mod, two languages: `example_script/example_script.lua` implements exactly the same two
  effects. Installed on its own it should behave identically; installed *alongside* the DLL, the
  script's hook stacks on the DLL's (logged as `ahead of 'example_plugin'`) and the two shakes add
  up, while the DLL loads first and keeps the `toRed` name, the script's attempt logged as a
  rejected conflict naming both.
- Two copies: install a second copy of `example_plugin.dll` under a different filename. Both are
  loaded (`bin\plugins\` is scanned via `FindFirstFileW`/`FindNextFileW`, so order follows normal
  directory enumeration, not necessarily alphabetical). `fcse.log` should show both hook
  `BeginPageRendering`, the later one `ahead of` the earlier, and exactly one win the `toRed`
  registration, with the other's attempt logged as a rejected conflict naming both. `Patch()`'s
  overlap-rejection path has no demo in the example any more - it's covered by `tests/` and by
  inspection (`src/api/patch.cpp`'s interval-overlap check is a few lines).
- **Real in-game verification is on you** - same as `tools/misc/modpatcher`'s own README status
  section, whose live-launch testing was done against a real Steam install, not by an agent. A
  real launch + gameplay pass (menu loads, a diamond pickup still increments, malaria curve still
  behaves, and - with `example_plugin` installed - the UI actually shakes and the HUD actually
  renders red-channel-only) is the remaining step to confirm full behavioral parity with the stock
  exe plus the plugin mechanism actually reaching real gameplay code.
