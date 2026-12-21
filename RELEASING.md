# Releasing

A release is set up entirely in the project's `CHANGELOG.md` — the version and the notes both come
from it. Running the workflow publishes what is written there, and fails if nothing was written.

## What releases

Each is standalone: its own changelog, its own workflow, its own tag series, released on its own
schedule.

| Project | Directory | Tag | Also declares its version in |
|---|---|---|---|
| JackAll | `tools/JackAll` | `jackall-<version>` | |
| FCSE | `tools/FCSE` | `fcse-<version>` | |
| UFCP | `mods/UFCP` | `ufcp-<version>` | |
| DevTools | `mods/DevTools` | `devtools-<version>` | |
| Vortex extension | `tools/vortex-farcry2` | `vortex-<version>` | `info.json` |
| Blender add-on | `tools/BlenderFC2` | `blenderfc2-<version>` | `blender_manifest.toml` |
| VSS Vintorez | `mods/vss-vintorez` | `mod-vss-<version>` | |
| Sky Overhaul | `mods/sky-overhaul` | `sky-overhaul-<version>` | |
| Sound Overhaul | `mods/sound-overhaul` | `sound-overhaul-<version>` | |
| Flashlight | `mods/flashlight` | `flashlight-<version>` | |
| Aiming Overhaul | `mods/aiming-overhaul` | `aiming-overhaul-<version>` | |
| Vehicle Overhaul | `mods/vehicle-overhaul` | `vehicle-overhaul-<version>` | |
| Combat Overhaul | `mods/combat-overhaul` | `combat-overhaul-<version>` | |
| Inventory Overhaul | `mods/inventory-overhaul` | `inventory-overhaul-<version>` | |
| Legacy Plugin | `mods/legacy-plugin` | `legacy-plugin-<version>` | |
| Third Person | `mods/third-person` | `third-person-<version>` | |
| Map Overhaul | `mods/map-overhaul` | `map-overhaul-<version>` | |
| Wristwatch | `mods/wristwatch` | `wristwatch-<version>` | |
| Outpost Overhaul | `mods/outpost-overhaul` | `outpost-overhaul-<version>` | |
| Weapon Customization | `mods/weapon-customization` | `weapon-customization-<version>` | |

The Blender add-on's release installs Blender on the runner before it builds. Blender builds its own
extension zips — a hand-made one will not install — so that is a build prerequisite there in the way
the MSVC toolchain is for FCSE.

## Cutting a release

1. In the project's `CHANGELOG.md`, add a section for the version you are releasing, above every
   older one:

   ```markdown
   ## [1.1.0] - 2026-08-23

   ### Added
   - ...
   ```

   Keeping an `## [Unreleased]` section above it, for notes still being written, is fine — a release
   skips it. Two projects declare their version a second time, and it has to agree: the Vortex
   extension's `info.json`, and the Blender add-on's `blender_manifest.toml`. Both are where the
   host application itself reads the version, and the add-on's also names the zip.

2. Commit and push to `main`.

3. Actions → the `<project> release` workflow → **Run workflow**. There is nothing to fill in.

The run takes the newest version in the changelog, builds, publishes the GitHub release under the
tag `jackall-1.1.0`, and uploads to Nexus Mods.

## What stops a release

Nothing is built until the changelog has been read, so a release that was not set up fails in
seconds rather than after a full build:

- the changelog documents no version yet;
- its newest version is already tagged, which is what happens when the changelog was not updated
  for this release;
- that version's section is empty;
- for the Vortex extension, `info.json` disagrees with the changelog;
- for the Blender add-on, `blender_manifest.toml` disagrees with the changelog;
- a version it requires on Nexus Mods is not uploaded yet (see below).

## What a release requires on Nexus

Every upload sets what its version requires on Nexus Mods, which is what Vortex reads to offer the
dependencies. `scripts/nexus_requires.py` works it out and sends it; the release runs it twice, once
before the build to stop when a required version is not on Nexus yet, and once after the upload. It
also switches the mod from page-wide requirements to per-file ones, so requirements set by hand on
the page stop showing.

- **FCSE**, for every FCSE plugin, comes from the plugin ABI: FCSE loads only a plugin built against
  its own `FCSE_API_VERSION`, so the range runs from the first FCSE release with the ABI the plugin
  builds against to the last one before the ABI changed, or has no upper end while it is current.
  The ABI of each release is read from its tag.
- **Anything else** goes in the project's `assets/nexus-requires.txt`, one requirement per line,
  alternatives joined by `|`, each a tag prefix and a version, with an upper end only when a version
  is known to break the mod:

  ```text
  ufcp >= 1.3.1
  vehicle-overhaul >= 1.1.0, <= 1.2.0
  ```

  Installers (JackAll, the Vortex extension) and anything only recommended stay out: Nexus has no
  optional requirement, and the extension sits under another game. They stay in the README and the
  page text.

When an FCSE release changes the ABI, its run caps the newest upload of every plugin built for the
old ABI at the last FCSE that loads it, so Vortex stops pairing them with the new FCSE.

`/release-check` fails the row `nexus requires` until each required version is tagged and the
`README-release.md` and page text state the same minimum, as `<name> x.y.z or later`. To see what
Nexus holds now and what each release would send:

```powershell
$env:NEXUSMODS_API_KEY = '<key>'; python scripts/nexus_requires.py check
```

## Where the notes go

`scripts/changelog.ps1` renders one section two ways and a release publishes both. Run it to see
either before releasing, adding `-Section Unreleased` to preview notes still being written:

```powershell
./scripts/changelog.ps1 -Path tools/JackAll/CHANGELOG.md -Render nexus
```

- `-Render markdown` — the section verbatim, as the GitHub release body.
- `-Render nexus` — plain text, as the Nexus Mods changelog entry. Nexus renders neither Markdown
  nor BBCode there, so headings become `Added:`, emphasis and backticks are dropped, links become
  `text (url)`, and each hard-wrapped bullet is joined back into the one line it reads as. Relative
  links resolve on GitHub but are dead text on Nexus, so keep changelog links absolute or drop them.
- `-Render version` — the version alone, which is the one the workflow releases.

## The mod page

Every project released to Nexus Mods keeps its page text in its `assets/` folder:

| File | What it is |
|---|---|
| `assets/nexus-summary.txt` | The page's summary, plain text, at most 153 characters |
| `assets/nexus-description.bbcode` | The page's description, BBCode, at most 4,000 visible characters |
| `assets/images/` | The pictures the page shows, uploaded to it by hand |

A release also sets its Nexus Mods page's summary and description from these, so the page describes
the version that just went out. A project without a description file keeps its page as it is.
`scripts/nexus_page.py` holds the rules the text is checked against: those two lengths, and headings
only from its fixed list, in that order. It also builds the page, opening every description with the
author's note and ending it with a line linking the project's source on GitHub and, on every page
but Legacy Plugin's, the Ko-fi badge, so the file itself leaves all of them out. The rules are checked three times: a hook as a session writes either file, the
assets row of `/release-check`, and `scripts/nexus-page.ps1`, which sends no page that breaks them.
`python scripts/nexus_page.py <project directory>` lists what a page breaks.

To change a page's text without a release, run Actions → **Nexus Mods pages** → **Run workflow**,
with the project directory, such as `mods/UFCP`. A page is only ever changed by naming its project.
To see first which pages would change:

```powershell
$env:NEXUSMODS_API_KEY = '<key>'; ./scripts/nexus-page.ps1 -Check
```

The page's ID is the `NEXUS_MOD_ID` in the project's release workflow.

## One-time setup per project

Nexus uploads are the only part that needs configuring. Until it is done the workflow logs a warning
for each artifact and skips it — everything else still runs.

1. Add the repository secret `NEXUSMODS_API_KEY` (Nexus Mods → Settings → API keys).
2. Fill in the `env:` block at the top of `.github/workflows/<project>-release.yml`:
   - `NEXUS_MOD_ID` — **not** the ID in the mod page URL. That URL ID is game-scoped, and the
     internal one is a composite UID: `(game_id << 32) | game_scoped_id`. Far Cry 2 is game 1471, so
     for any mod on that page it is `6317896892416 + <the ID in the URL>` — 368 gives
     6317896892784, 370 gives 6317896892786. The API answers with the same number:

     ```powershell
     $key = Read-Host 'Nexus API key'
     (Invoke-RestMethod 'https://api.nexusmods.com/v3/games/farcry2/mods/368' -Headers @{ apikey = $key }).id
     ```

     Needed only so a release can post its changelog entry; without it the upload still happens,
     minus the changelog.
   - one `NEXUS_FILE_*` per artifact — on the mod's Files tab, under "API Info".

An upload adds a version to a file entry that already exists, so each artifact needs its file
created by hand on the mod page once. The version it replaces is archived.

## Adding a new project

1. Lay a mod out as `docs/docs/modding/mod-skeleton.md` says, and give it a `CHANGELOG.md` with no
   version sections yet - its first release writes the first one.
2. Give it `assets/nexus-summary.txt` and `assets/nexus-description.bbcode` (see [The mod page](#the-mod-page)).
3. Copy the nearest `<project>-release.yml` and change the tag prefix and directory it prepares
   from, the build steps and tests, the artifact names and the Nexus `env:` block. A copied FCSE
   plugin's workflow already carries the two `nexus_requires.py` steps and the checkout with
   history they need; change the tag prefix in both. A layer with `mods/worlds/testrange/`, the
   copies for DevTools' test range, takes it out of the stage before zipping, as
   `aiming-overhaul-release.yml` does: a player's game has no such world.

A weapon replacement has no build steps to change: it ships the `layer/` that is already checked in.
Copy `vss-release.yml`, which packages one, and only its directory, tag prefix, artifact name and
`env:` block differ. It also needs a `README-release.md` — the repository README links to sibling
directories by relative path, and every one of those is dead once the file is alone inside a zip.
