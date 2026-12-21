---
name: nexus-page
description: Use when writing or changing a project's Nexus Mods page text - assets/nexus-summary.txt or assets/nexus-description.bbcode - for a new mod, a release, or a fix to a page
---

# Nexus page

A Nexus page tells a player what the mod changes in their game, what it needs, how to install it and
what can go wrong. Nothing else. `scripts/nexus_page.py` checks the measurable rules on every write
(a hook), at `/release-check` and before `scripts/nexus-page.ps1` sends a page; the rest is on you.
`python scripts/nexus_page.py <project dir>` lists what a page breaks.

## Summary: `assets/nexus-summary.txt`

At most 153 characters. A list of the mod's important features, a few words each, as a player would
name them, so a glance tells them what they get: "Aim sway, leaning, PiP scopes, tracers, holster,
hit effects, gun blur". No sentences, no adjectives, no slogan, history, credit or requirement.

## Description: `assets/nexus-description.bbcode`

At most 4,000 visible characters, spoilers included. `nexus_page.py` adds the author's note above it,
and below it the source line and then the Ko-fi badge (every page but Legacy Plugin's), so the file
holds none of them.

Sections in this order, a heading exactly as written, `[size=4][b]Heading[/b][/size]`, no other
heading markup. A section with nothing to say is left out.

1. **Features** (a fix collection: **Fixes**). The description starts here: Nexus shows the summary
   above it, and the author's note goes above that. A fact an opening line would have carried goes
   into the section it belongs to. A video or picture follows the Features list.
   One bullet per feature, `[*][b]Name[/b] - what you see, hear or do differently.[/*]`, about 25
   words at most. A feature that changes how the game already behaves says both: "In the game, every
   soldier has three grenades that never run out. With the mod, each has one." What the game does
   comes from the mod's README or the docs, never from a guess; where they don't say, the bullet
   gives the mod's side only. A number stays when the player acts on it: a key, a range they set, a distance
   they judge by.
   - Detail that still lists features may follow the list in one `[spoiler]`, always bare: Nexus
     does not support `[spoiler=Title]`. A plain line before it says what it holds.
   - Detail that is overly specific (distances, timings, rule tables, internals) is cut; the page
     links the README section that holds it.
2. **Settings and controls**. Where the switches are, new keys and their defaults, keys it moves, the
   ini where values live only there.
3. **Requirements**. The fixed line below.
4. **Installing**. The fixed block below, word for word.
5. **Game settings**. How to set the game up to play with the mod, one bullet per setting:
   - A mod that draws through DirectX 9: `[*][b]DirectX 9[/b] - Set it in Options → Display →
     DirectX Version.` then exactly what only shows on DirectX 9, or "The mod only shows its
     features on DirectX 9." when nothing does without it.
   - A mod whose look depends on the graphics options (Sky Overhaul: Bloom, HDR): that it only looks
     like the pictures with every setting in Options → Video at its highest, naming the ones it
     needs.
   - Any other setting it needs, such as Depth pass quality, and what is missing without it.
6. **Saves**. One line, not a list: `[b]Mid-game:[/b] You can.` and then, in plain words, what may
   stay wrong in a game in progress and how it gets fixed, or what the player loses on removal:
   "Some wrong values may stick to the guns in your inventory, but if you replace them with new
   ones, they will be fixed." Whether something stays wrong depends on whether a save keeps what the
   mod changes (`docs/docs/file-formats/savegame.md` lists what a save captures). Plugin effects,
   controls, sounds, text and brains are not kept: "A save keeps nothing this mod changes."
7. **Compatibility**. Only named mods and tools, each with what to do about it ("VSS Vintorez - Put it
   below this mod in the load order"). A line about a kind of mod ("weapon mods", "mods that change
   the HUD") is left out; no named mod, no section. Order between mods is said as which overrides
   which ("VSS Vintorez should override this mod"), never as below, above or the load order.
8. **Known issues**. What does not work yet or works wrong, that a player will actually run into;
   unfinished parts; text only in English. A corner case nobody meets in play (quitting within a
   second of a load ending) stays in STATUS.md.
9. **For modders**. Two or three lines and a link, where a modder can build on it.
10. **Credits**.

Long material never goes on the page: a tool's manual is on the docs site
(`https://jbebe.github.io/farcry-sdk/...`), a mod's detail in its README on GitHub, and the page
links there.

### Fixed blocks

Requirements: FCSE is the requirement and Far Cry 2 1.03 is FCSE's, so the game's patch goes on the
FCSE line. The line states the minimum `/release-check`'s nexus requires row expects, as
`FCSE x.y.z or later`. The installer is no requirement, and the DirectX version and graphics options
go in Game settings. A mod without FCSE has no Requirements section.

```
[size=4][b]Requirements[/b][/size]
[list]
[*][url=https://www.nexusmods.com/farcry2/mods/368]FCSE[/url] 1.5.0 or later (which needs Far Cry 2 patch 1.03).[/*]
[/list]
```

Installing: Vortex is the way to install, in one click; JackAll is the fallback for a player without
Vortex. Prose, not a list, since they are not two things to do. Never link the Far Cry 2 extension
or name its version: selecting the game in Vortex is what keeps it at the newest version, and a
downloaded copy goes stale. No steps for setting up Vortex either: a player who picks Far Cry 2 in it
gets the extension with it. JackAll's version goes in only when an older one gets something wrong; a
mod without FCSE drops "and offers to get FCSE".

```
[size=4][b]Installing[/b][/size]
Click [b]Mod Manager Download[/b] on this page. Vortex installs the mod in one click and offers to get FCSE if you don't have it.

Not using Vortex? Install it with JackAll 1.10.0 or later instead: [url=https://jbebe.github.io/farcry-sdk/jackall/installing-mods/]how to install a mod with JackAll[/url].
```

An exception is one more paragraph: a file to remove first, a by-hand copy.

## Writing

- Simple English, the way you would tell a friend: short, complete sentences in everyday words. No
  semicolons, no colon packing two thoughts into one line, no clipped phrase that drops its verb.
  "Each heartbeat shakes the crosshair, higher heartbeat sways the aim wider", not "Each beat jolts
  the aim; a racing heart sways wider".
- A feature's name says plainly what it is: "Reworked recoil", "Hit effects", "Weapon inertia". Not a
  catchy phrase such as "Recoil that stays".
- When the bold name is what the sentence is about, it is the sentence's subject: "[b]VSS
  Vintorez[/b] should override this mod", "[b]The menu cursor[/b] follows a slow mouse movement".
  Never "Name - It should ..." or "Name - it follows ...".
- One bullet per topic, not per sentence. The new keys, the defaults they move and that every key
  can be rebound are one bullet; the on/off switches and the ini values are another.
- No tips on how to play ("the moment to shoot").
- A feature is something the game does not already do. A retuned value of a stock mechanic (the
  operation manuals' accuracy) is not a feature.
- Exact about what happens: shots leave the barrel, not the eye.
- Second person, present tense, in the player's words: what you see, hear, press, carry.
- A restriction says what you cannot do, in plain, formal words: "You cannot equip it in a vehicle or
  while swimming", not "It does nothing at the wheel or in water". It goes in the feature's own
  bullet, not in Settings and controls. The wording holds in
  `README-release.md` and the changelog, which players read too.
- Say what it does, never how good it is: no real, realistic, proper, better, serious, immersive. A
  design aim stated as a fact is fine: "each gun hits as hard as its real cartridge".
- No engine, hook, data-file or function talk unless the player acts on it (a file to delete, a log
  to send, an ini to edit).
- No history: no "used to", "no longer", "now", no older versions of this mod or another. A minimum
  version is "x.y.z or later" and nothing more; a migration step belongs in the changelog.
- No defensive filler ("leaves the HUD alone"), unless a player would expect the mod to touch it.
- No literary turns, slogans, rhetorical triplets or "not X but Y".
- Unfinished, untested and broken things are said plainly, in Saves or Known issues.
- One term per thing on every page: "Options → Mod Configuration Menu", "Far Cry 2 patch 1.03" (a
  1.03 is Steam's or GOG's, so the store goes unsaid), "JackAll".
- A changed page needs the user's page-text approval again (`/status`).
