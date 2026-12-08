# Changelog

Notable changes to Dialog System, loosely following
[Keep a Changelog](https://keepachangelog.com/en/1.0.0/).

## [Unreleased]

### Added
- **Conversations with NPCs.** Use on an NPC starts one: the view turns to them and holds, they speak
  recorded lines with subtitles, a gesture and lip motion, as loud and as far-carrying as the
  mercenaries' chatter, and the player answers from a list.
- **The list of answers on the HUD,** in the subtitle's font and place: the mouse or the wheel moves a
  gun stain from row to row, a left click picks. Every list ends with a way out: Goodbye, in each
  language, or the dialog's own words for it. Once no answer can follow, the click gives the view and
  the controls back while the NPC talks on.
- **Dialogs written as Python data tables,** like the other mods' build data. One command builds a mod's dialogs into Domino graphs, voice banks and
  strings.

### Fixed
- **Dropping the last reference to an entity** called the engine's free with its argument in a
  register instead of on the stack, so it freed whatever the stack held, or nothing.
