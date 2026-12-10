---
sidebar_position: 11
---

# The wristwatch

**Status:** designed 2026-12-08. The mod is `mods/wristwatch`: an FCSE plugin plus a data layer. The
worn watch, the key, the raise, the skip, the protection and the eight remade animation banks are
written; none of it has been seen in game, the banks only in renders. How the stock bed and watch work
is in
[the bed and the watch](../modding/interactive-objects.md#the-bed-and-the-watch) and
[sleeping runs the clock fast](../engine-internals/time-of-day-and-lighting.md#sleeping-runs-the-clock-fast).

## The goal

- **A watch on the player's wrist all the time**, showing the game's time, in place of the palm-held
  one the game raises only at a bed.
- **Raised with a key, anywhere on foot**, to read it, and to pass time with its dial when it is safe
  to.

## Decisions

All dated 2026-12-08.

- **The watch is the stock one** (`watch.xbg`) **at half size**, on a leather strap cut from Reuben's
  arm mesh with his own watch case taken out. Everything is stock art; the mod draws nothing new.
- **It is sunk into the wrist**, so the strap runs into the case and not under it.
- **It is worn on the left wrist, always**, with the held item in hand, and shows the game's hour and
  minute.
- **A new rebindable key, a toggle like the map's**, on `6` by default, free in the stock game and in
  our mods. It puts the held item away and raises the left wrist, the forearm level across the
  view and the dial upright in the middle, the elbow out. Pressed again it lowers. It switches like
  any held item: 6 swaps the map or another gadget for the watch, and a weapon's or the map's key
  puts the watch away for that item, the dial open or not (2026-12-10, the user: it "doesn't work
  like the other equipments like map and weapons"). The watch's idle state joins `weapons.gosm.xml`'s
  `AllowWeaponSwitch` group, which it was never in; the inventory stays locked through the raise only
  until the watch is up, and where it was locked already; only the plugin's own lowering puts the
  backed-up item back. Esc opens the pause menu, not the bed's cancel (the user, the same day: "esc
  should not cancel the watch view, it should bring up the pause menu"); at a bed it still ends the
  dial.
- **At the wheel the key does nothing.** The watch is still worn and seen.
- **The bed uses the same view.** The palm-held watch never shows; the bed's turning of the dial is the
  worn watch seen from the raised wrist, with the right hand turning it.
- **Fast-forward from the watch is a setting**, on by default. At a bed it is exactly the stock sleep,
  heal and autosave included. Outdoors it is allowed when:
  - at least one safehouse is unlocked,
  - the player is on foot,
  - the map could be raised there (not in a scripted sequence), and
  - no enemy is alerted. While one is, the dial stays locked.
  An alerted enemy is any merc within about 200 m that is suspicious, searching or fighting.
- **Outdoors the player keeps their own view**, the wrist raised, the hands and the sky racing. **No
  heal, no autosave.** After it the watch lowers and the gun comes back by itself.
- **The player is protected while the clock runs fast**, whether at a bed or outdoors: the AI ignores
  the player and nothing can hurt them. The stock sleep protects nobody. Vehicle hits are covered too, because the
  AI is not hostile; the game's god mode reaches no vehicle damage path.
- **The input is locked during a skip as at a bed**, for 1 to 11 s. With the watch raised and the dial
  closed the player can still walk, as with the map.
- **A gloved arm** (Quarbani, Marty) wears the watch over the glove; the fit is measured per
  character.
- **The fit is judged by the poses seen constantly**: the guns' idles, walking, sprinting, aiming and
  the watch's own hold. A little clipping in a rare clip, a reload, an unjam or an idle fidget, is
  acceptable.

Dated 2026-12-09, replacing the wrist and the hold above:

- **The watch is worn on the inside of the wrist**, as soldiers wear it: the watch and strap turned
  180 degrees round the arm, 12 o'clock toward the thumb, the strap's opening under the case.
- **The raised hold brings the forearm up from below**, leaning in about 40 degrees from upright,
  elbow low by the body, palm turned to the eye; the dial reads tilted, 12 o'clock to the upper left.
  An upright forearm would put the dial on its side, since the strap runs round the wrist.
- **The right hand stays stock.** The left arm brings the worn watch's dial to where the stock watch's
  dial is in every frame, so the right arm, the stock watch hidden in the hand and the game's pull on
  the right hand are all the game's own. The stock hand carried over onto the worn watch, shrunk to its
  bezel and lifted clear, jerked in game as the pull fought it; a right hand made for the new hold was
  tried and stopped. The dial's turn about its face stays 43 degrees off the stock one: matching it
  would need the elbow past the arm's reach.
- **The one derived model stays.** The stock watch could be used unchanged and scaled in game, but the
  strap exists only as part of Reuben's arm mesh, so a cut-out model is needed either way.

## What the pose study found

A study scene fitted the watch to every first-person arm and posed the arms with IK:

- **The wrist cannot take the palm-held watch's place.** Held in the stock position the watch sits in
  the palm; moved to the wrist, the left arm falls about 5 cm short of it, and the stock right hand,
  which reaches for the palm-held watch, lands on the left hand.
- **A natural left-arm pose, with the right hand carried over, works.** The left forearm is level,
  elbow out, the dial upright; the right hand's stock turning is re-applied relative to the worn watch.
  The user first wanted the right hand untouched, then picked this pose.
- **The wrist is bit-identical on the Andre and Warren sets.** Quarbani and Marty wear gloves over the
  forearm; Andre and Frank carry a thin cord on the left wrist.

## How it is built

- **Two watch entities.** The *worn* watch is ours, a new archetype with no persistence, bound to the
  bone `L D Forearm twist U` of the player's body at a fixed mount (the wrist, dial normal along the
  back of the hand, 12 toward the little finger, the case sunk about 10 mm from resting on top). It is
  spawned once the local player exists and again after a world change or load. The *stock gadget* is
  kept for what the game ties to it, the state machine, the dial input and the sleep, and its mesh is
  hidden. Making the stock gadget the worn watch would put a saved entity on the forearm, which a save
  would keep after the mod is removed.
- **The model** is the stock watch's parts scaled to half about the root, plus a strap part skinned to
  the case. The hands are written from the game's clock with the stock formula; the bezel ring follows
  the stock dial angle only while the dial is open.
- **The eight stock banks are replaced in place**, under their stock names, so no MOVE or dependency
  entry changes and no MOVE value is claimed. Only the left arm's tracks change: each frame it puts the
  worn watch's dial on the stock watch's dial. The right arm's tracks and the reference clip stay
  stock, and the hidden watch's own clip is rewritten only so it stays at its stock place in the world
  while the left hand moves, since the right hand's IK path is bound to the participant `watch`.
- **The hold has zero wrist roll.** The forearm's twist bones are constrained, and where the engine
  evaluates that constraint nobody has traced
  ([sixteen bones are solved](../file-formats/skeleton.md#sixteen-bones-are-solved-not-animated)), so
  the pose gives the engine no roll to distribute.
- **The key is a signal the plugin listens for.** The raise does what the bed's use does, minus the
  bed, and the lowering sends the stock `skip_sleep`. Without a bed the stock `usegadget` would lock the
  pawn up, so the plugin swallows it and turns it into its own confirm. The control mode is set before
  `OnEquip` runs, so no event has to be built. The bed's ordinary sleep is unchanged.
- **The skip is run by the plugin on the stock curve.** The wake time is the stock rule; each frame the
  time scale follows the curve's five knots until the clock reaches it, then the scale it found is put
  back. The stock time-passing sound and mix are played, the `cinematic_nopausemenu` action map locks
  the input, and a 20 s real-time limit and resets on every world change put everything back if
  something fails.
- **Protection is one rule:** while the time scale is above 100 (normal is 6) the plugin sets
  `ai_IgnorePlayer` and god mode, and puts back what it found when the scale drops. It reaches the
  stock sleep without a hook on the bed, and DevTools' time-scale setting above 100 too, which is
  kept: it is a developer tool (2026-12-09).

## Not yet seen in game

- The look on the arm, on the default arm and a gloved one.
- Whether binding an unsaved watch to the saved pawn leaves anything in a save.
- Whether the bound watch draws with the first-person arms, and on the whole body in cutscenes and
  Third Person.
- The eight banks, their layering with the shared idle, and the right hand on a 39 mm bezel.
- What mercs do when the ignore ends, and whether Combat Overhaul's perception honours
  `ai_IgnorePlayer`.
- The real time of a 1 h and a 12 h skip against the curve's calculated 0.9 s per hour.

## Open

- **Whether a save made while the watch is raised** restores the equipment backup; the raise's state is
  not saved.
- **Arms the one fit does not serve:** Josip's wrist is 4.8 mm thinner, and the arm Flora, Michele
  and Nasreen share is 3.2 mm thinner with a strap ring too small for it; Andre's cord and Frank's
  wristband lie under the strap (`mods/wristwatch/model/fit.md`).
- **Collisions** with Inventory Overhaul (the equipment backup with two guns, the notebook swapped
  for the watch as the map is), Map Overhaul (the sheet swapped for the watch; the watch under the
  sheet), Aiming
  Overhaul (Q and E lean on foot, turn the dial in the watch's map), Third Person, Combat Overhaul and
  Scubrah's Patch (which replaces the plain raise bank and edits `bedroll.gosm.xml`).
