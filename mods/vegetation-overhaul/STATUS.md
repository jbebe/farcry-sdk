# Vegetation Overhaul

Purpose: Trees that look more like the real ones: each species' model tuned toward its real namesake.
Stage: unfinished

## Features

- [scrapped] Tree wind: the engine's spring per branch, its numbers from the branch's thickness, a steady push by our own wind curve with the game's gust swinging it about 30% - the user: "Let's work on how the tree moves, let that be the first goal to make that feel right" and "Lets implement it." (2026-11-23); each branch's thickness read halfway along, so a trunk running on as the crown's leader moves - the user's pick 1a (2026-11-23); then user: "I can't see where wind is blowing ... I can't set a constant wind that would tilt the trees and bushes" and "We can't make it look better ... it's a mess", the engine's two-angle branches answering one wind each their own way; scrapped by the user: "Let's scrap the whole idea" (2026-11-23), a sway step and posing of our own turned down for now; the code kept at the local tag shelf/vegetation-tree-wind, what was learned in docs/docs/engine-internals/realtree-wind.md and docs/docs/design/vegetation.md
- [scrapped] Tree wind, the small fix: light wind uses each species' light-wind values and per-branch noise, each tree's gust late by its own lag - the user's pick 2b of the talk (2026-11-23); built, then held with the leaves to start the tree's motion from zero (2026-11-23), the code kept at the local tag shelf/vegetation-wind-leaves; scrapped with the tree wind (2026-11-23)
- [planned] Tree shapes: each species' proportions, crown shape, branch angles, leaf-card size and density tuned toward its real namesake, by an in-place .rtx skeleton transform; no species replaced or added, no new textures - user: "we dont want to change the species, we just need to finetune their models" and "dont generate new leaf-textures" (2026-11-23)

## To validate

## Approvals

## Checks

## Release order

## Collisions
