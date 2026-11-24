---
sidebar_position: 10
---

# Dialog

**Status:** designed 2026-11-24. The conversation runs end to end at Pala's bus station, built by
`mods/dialog-system` and `mods/bus-stop`, the list of answers drawn on the HUD. Marked
**(proposed)** are choices not yet agreed.

## The goal

- **Conversations as in Skyrim, not Stalker.** The NPC always speaks, in a recorded voice; the player
  has no voice and answers by picking one of a few written answers.
- **For new content only.** Dialogs belong to new missions and quests; the game's own conversations
  stay as they are, and the only duty toward them is not to collide.
- **Easy to write.** A new dialog is a file in the mod and one command, not engine work.

## Decisions

- **Use starts it** (2026-11-24): the use hand on the NPC, as the game's own briefings.
- **The NPC talks, then shows the answers, or the hand to go on** (2026-11-24), as the base game does.
- **The view turns to the NPC and holds** while the list is up (2026-11-24); the mouse or the wheel
  moves the highlight and the left button picks.
- **Every list ends with Goodbye** (2026-11-24).
- **The player is let go at the click** (2026-11-24) once no answer can follow, Goodbye or a last pick:
  the view and the controls come back while the NPC says his last line, and the hand returns when he
  is done.
- **Voiced from the start** (2026-11-24): recorded lines, with the game's subtitles and lip motion.
- **As easy to hear as the mercenaries' chatter** (2026-11-24): their loudness, −14 LUFS with the
  peaks limited, and the curve their chatter fades with, out to 80 m, where mission dialogue's falls
  away by 40 m.
- **Written as a Python data table, shipped as Domino** (2026-11-24): the dialog's source is a Python
  file in the mod setting a `DIALOG` table, as the other mods keep their build data (YAML at first,
  changed for that consistency); the generator builds it into a Domino graph that holds the dialog,
  with the lines in the string table so they can be translated. No file of its own is read at run time.
- **The helpers are a mod of their own**, Dialog System; a mod with dialogs requires it. The first is
  Bus Stop, a ticket seller at Pala who for now pays a diamond in place of the ride.

## The list of answers

Designed as an HTML mockup over a frame from the game, from the game's own fonts and UI textures.

- **Left aligned, in the subtitle's font and size** (2026-11-24): `arial_cyrillic_25` as the HUD's
  subtitle draws it, grey with a soft black shadow, centred low on the screen where the subtitle sits.
  The first mockup's Far Cry brush font was not the subtitle's.
- **The highlighted answer on a black box**, padded a little beyond its text (2026-11-24).
- **Kept for the next round** (2026-11-24), from 27 variations:
  - the highlight as a black box, the other rows dimmed, the HUD's brown text box, a pencil-red bar,
    dark text on a white halftone strip, or a gun stain;
  - behind the list, a dark halftone panel, a smoke band along the bottom, or letterbox bars with the
    list in the lower bar;
  - the list to the right of the speaker, with glowing dots.
- **Picked: a gun stain under the highlighted answer** (2026-11-24). The answers are in the subtitle's
  grey at 0.6, the highlighted one white over two of the HUD's own `hud_gun_stain` stretched to its
  text. Built in the HUD as six rows filled from the bottom up.
- **Turned down** (2026-11-24): the Far Cry brush font, paper in the scene (post-it, paper strips,
  the save card, scraps), pointers and icons beside the row (the use hand, arrows, the mouse and pad
  buttons, diamonds, a check mark), a scribble or an ink splatter, brush lines around the row, all
  answers on one line, and the stops two by two.
