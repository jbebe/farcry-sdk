# JackAll

A mod manager for Far Cry 2.

The name is for the Jackal, and for *jack of all trades* — the point is one tool that covers the
whole job, instead of the half-dozen single-purpose converters and a `.bat` file the community has
had to string together until now.

## What it does

Presents every game archive as one browsable filesystem, lets you replace or revert individual files,
and compiles the result into a real `patch.dat` / `patch.fat` that the **stock, unmodified engine
loads**. No DLL, no injection, nothing running inside the game process — and the mods it produces are
ordinary patch archives, so they're shareable with people who don't use this tool.

- **Mods tab** — an ordered list of mod zips and mod folders, applied top to bottom (later wins). Your
  own edits go to the active layer, applied last: `workspace\`, or a mod folder you make active so
  that you edit that mod in place.
- **Files tab** — the merged view of all 13 archives, as the engine resolves them. Anything a mod
  supplies is highlighted, so "what have I actually changed" is answerable at a glance.
- **Export as .fc2model** — on any `.xbg`, collects the model, its materials, textures, rig and
  (optionally) every animation bank that names it into one decoded file a 3D editor can open with no
  format code of its own. **Apply .fc2model** stages what an editor changed back into the active layer,
  listing every game file it will touch first. See
  [`.fc2model`](../../docs/docs/file-formats/fc2model.md) and
  [`tools/BlenderFC2`](../BlenderFC2/README.md).
- **AI tab** — how the NPCs see, shoot, move and take damage, tuned per archetype or many at once;
  how often they use optional tactics such as grenades and flares; and the brain workspaces as a
  behaviour tree whose task parameters you edit. See [AI](../../docs/docs/engine-internals/ai.md).

JackAll is also where every Dunia format actually lives — `.xbg`, `.xbm`, `.xbt`, `.skeleton`, `.mab`
and the rest, each with a corpus gate beside it that holds the codec to the shipped bytes.

A mod zip is just a tree of relative paths (`worlds\world1\generated\…`) — exactly what unpacking an
archive already gives you, so existing community mods drop straight in.

## Safety

`patch.dat` is backed up to `patch.dat.vanilla` before the first build, and **every build regenerates
the patch from that backup**, never from whatever is currently on disk. Shader files go to
`shadersobj.dat` instead, the one archive the game reads them from, rebuilt the same way from
`shadersobj.dat.vanilla`, made at the first build that has a shader. So:

- building twice produces identical bytes (you can't accumulate corruption by clicking the button),
- disabling a mod and rebuilding genuinely removes it,
- a failed build leaves the game untouched — the new patch is written to a temp file and only swapped
  in once it's complete.

`common.dat`, `worlds.dat` and the rest are opened read-only and never written.

Everything the app does is also a CLI verb, and `jackall-cli` is what the mod build recipes under
`mods/` actually run — see [replacing a weapon](../../docs/docs/modding/replacing-a-weapon.md).

## Layout

```
JackAll.exe         one self-contained file - no .NET install needed
jackall-cli.exe     the same engine on the command line: mod build/restore/inspect/lint,
                    archive extract, fc2model export/extract/inspect, xbt, xbg, fcb, rml,
                    mgb, mft, move, spk, sbao, sav, xref, domino check, ai
config.ini          your game folder + the mod list; hand-editable, comments preserved
data\               shipped/generated support files - nothing here is hand-edited
  .itemhashes         hash -> filename dictionary (161,686 names)
  .fcbclasses         .fcb class/member name-and-type config
  .archivehashes      known-good hashes for a clean 1.03 install's archives
  .appcache           sniffed file types + decoded `.fcb` structure; delete it if you reinstall the game
  ffmpeg.exe          bundled so .sbao audio import/export works out of the box
workspace\          your staged edits, as plain files
```

`.appcache` is why startup is ~400 ms instead of ~1.2 s. A quarter of the game's entries have no
recovered filename, so the only way to know what they are is to read their first bytes — 50,000-odd
random seeks, which is fine on an SSD and ruinous on a mechanical drive. The archives never change,
so neither do the answers: they're sniffed once and written down. It's a pure optimisation — delete
it, corrupt it, truncate it, and the tool just rebuilds it on the next launch.

The archives are indexed by CRC32 of the filename, and the community's dictionary is incomplete —
about 54,000 of the game's 214,000 files have no recovered name. Those are still fully usable: they
get an extension sniffed from their header and appear under `_unknown\`, and an edit to one is staged
as `_hash\<crc32>.<ext>`, which the builder writes at that literal hash. Nothing is unmoddable just
because nobody knows what it's called.

## Building

```
dotnet build            # or open JackAll.sln
dotnet test             # under a minute
```

Format tests run on a few real files Ubisoft shipped, because that's the only real authority on the
format: two or three per format, each picked for a special case, not every file of a type. They live
in `src/JackAll.Tests/Fixtures/<Format>/`, which is gitignored because the files are Ubisoft's. Without
them the tests that need them no-op, and a `RequiresFixture` canary per class says so. The end-to-end
tests also use the installed game, if it's present: a no-mod build reproduces the real `patch.dat`
byte-for-byte.

`Fixtures/manifest.tsv` lists every fixture by SHA-256 and where it comes from, so you can restore
the same files from your own copy of the game. You need:

- Far Cry 2 1.03 from Steam. GOG's patch archive is different, so the restore refuses a GOG install.
- Two mods from Nexus, saved unrenamed in one folder:
  [Functional Outposts](https://www.nexusmods.com/farcry2/mods/324) 1.1
  (`Functional Outposts-324-1-1-1712706610.zip`) and
  [Far Cry 2 Relaxed](https://www.nexusmods.com/farcry2/mods/279) 1.2 (`Far Cry 2 Relaxed-279-1-2.zip`).

```
dotnet build src\JackAll.Cli -c Release
src\JackAll.Cli\bin\Release\net10.0\jackall-cli.exe fixtures restore src\JackAll.Tests\Fixtures --game "C:\Program Files (x86)\Steam\steamapps\common\Far Cry 2" --mods <the Nexus folder>
```

The restore writes only what is missing or differs, so running it again is safe. After adding or
changing a fixture, `fixtures record` with the same folder and `--game` writes its line. A Nexus file,
a file committed to git (the Caveat font and its licence) or a Far Cry 3 file gets its line written by
hand, and so does a removal: `record` keeps the line of a file that is not in the folder. The restore
names each Far Cry 3 file and its path in `fc3_main.fat` (source `farcry3`), or in the 28 Sep 2012 Xbox
360 prototype's `multicommon.fat` (`farcry3-x360`), to unpack with Gibbed's Dunia 2 unpacker.

## Credits

Fonts are drawn with FreeType. Portions of this software are copyright © 2023 The FreeType Project
(www.freetype.org). All rights reserved.
