---
sidebar_position: 9
---

# Vegetation

**Status:** Vegetation Overhaul, research only, grass first. The tree wind was built and scrapped on
2026-11-23. The research into Far Cry 3's vegetation and RealTree step, and what fire needs from a
replacement, is in `mods/vegetation-overhaul/research/`. How the engine sways a tree is in
[RealTree wind](../engine-internals/realtree-wind.md).

## The goal

- **Wind leans a tree downwind** and holds it there, the gusts swinging it about that lean, instead
  of rocking it back and forth around where it stands in still air.
- **Each part bends by its strength:** the trunk hardly, the limbs some, the twigs most.
- **Trees look like their namesakes** in their biomes.

## Decisions

- **A mod of its own** (2026-11-23), Vegetation Overhaul, which shares nothing with Sky Overhaul in the
  engine or in the data: Sky Overhaul sets the wind's force, this mod decides what the trees do with
  it.
- **No species replaced or added, no new leaf textures** (2026-11-23). Each model is tuned toward its
  real namesake: proportions, crown, branch angles, leaf-card size and density.
- **The tree's motion first, from zero** (2026-11-23). The first wind and leaf work (light winds on
  each species' light-wind values, each tree's gust late by its own lag, leaves folding and rattling
  on their twigs) is held at the local tag `shelf/vegetation-wind-leaves`.
- **The engine's spring, its numbers tuned** (2026-11-23). No step of our own: each branch keeps the
  engine's damped spring, and the plugin writes its numbers.
- **Gusts as the game times them** (2026-11-23), swinging the push about 30% either way around a
  steady push instead of from nothing to twice it.
- **Real bends in a gale** (2026-11-23): a trunk a few degrees, limbs 10 to 25, twigs up to about 45.
- **One rule from the skeleton** (2026-11-23): every branch's numbers come from its own thickness, by
  a gale bend and a sway speed at 2 cm, 10 cm, 30 cm and a metre; touches by type only where the
  garden shows a need (palms: the trunk stiffer, the fronds freer).
- **Thickness read halfway along a branch** (2026-11-23). A trunk runs on as the crown's leader to a
  leafy top, and the big acacias' trunks start 1.3 to 1.5 m thick, so read at the base that whole
  leader stood still while the rest of the tree moved; the baobabs' limbs leave the trunk as thick.
  Halfway along also passes over the thin stub some trunks start on.
- **Worked out as a tree loads, tuned live** (2026-11-23), in a window in DevTools' overlay, kept in
  `bin\vegetation-overhaul.ini`.
- **One set of springs, our own wind curve** (2026-11-23). A spring set right for a gale is right for
  a breeze too, so the engine's light-wind set stays unused and the push grows with the wind's force
  as a power of it, in place of the game's jump above force 80.
- **The still-air pose stays the game's** (2026-11-23): each branch keeps the game's stiffness factor,
  which sets where gravity leaves it, and the bend and sway are made with the gain and mass.

- **Tree wind scrapped** (2026-11-23). Built as above and tried in the garden, it showed what the
  engine cannot carry, all of it hidden in the game by the trunk's rocking:
  - **No direction reads.** A branch's direction is two angles from upright, so a spreading branch is
    pushed up, down or not at all by which way it points. With the trunk stiff and the branches free,
    every tree and bush answered the same wind its own way.
  - **No steady tilt shows.** The only parts that turn a steady push into a lean downwind are the
    upright ones, and holding the trunk to a few degrees left the rest bending up and down.
  - **The settings never show cleanly.** A leaf is pinned to its node and shows its whole chain, and
    the trunk is one branch from the ground to the crown's top, so a branch's own numbers are only a
    part of what is seen.
  - **The wind cuts out at random** for a branch on any frame its noise draw is low.

  Making it right needs a sway step and posing of our own in 3D; the user turned that down for now.
  The code is kept at the local tag `shelf/vegetation-tree-wind`.
- **No vegetation mod for now** (2026-12-13). The user removed Vegetation Overhaul with nothing of it
  built.
- **Vegetation Overhaul again, grass first** (2026-12-15): the vegetation far more realistic with
  the frame rate kept, or only a little lower; grass because it is "the most important part of the
  game".
- **Fire keeps working** (2026-12-15). Trees and bushes therefore stay RealTrees: their flames,
  charring, dying leaves and falling burnt branches all run on the skeleton. Grass can be any mesh
  with the `Grass` material, since fire's zones are areas of ground, not meshes.
- **Far Cry 3 for its RealTree code, not its models** (2026-12-15).
- **The grass the user wants** (2026-12-15): not tufts turned to face the camera, but dense grass
  that reads as real all around the player in the savannah, by "a new generation grass algorithm
  under dx9" that keeps the frame rate; little variety needed; looking down, the grass leans away
  from the player standing in it. The user's intent, with the plan free to change.
- **The engine places the grass; the tuft is ours** (2026-12-15, the user's pick). The game keeps
  placing, culling, burning and hiding the player in its tufts. Each tuft becomes dense real blades
  near the player and lighter cards far off, drawn by a grass shader of our own: the tuft's stored
  turn in place of facing the camera, wind on each blade, fades between the detail levels. Density
  comes from heavier tufts, not more of them, so the CPU's cost per tuft stays as it is.
- **Grass leans away underfoot in the shader** (2026-12-15, the user's pick): each blade within
  reach of the player's feet leans away and springs back as the player walks on, in place of the
  game's displacement, which tilts whole tufts.

## Ideas

- **Tree shapes:** each species' proportions, crown, branch angles, leaf-card size and density tuned
  toward its real namesake by an in-place `.rtx` skeleton transform, under the no-new-species rule
  above.
- **Leaves that fold and rattle** in the wind, pinned at the twig (held, see above).
- **A sway step and posing of our own**, every branch bending along the wind in 3D by its own
  settings, the engine's breakage, regrowth and hit reactions handed to it (turned down for now).
