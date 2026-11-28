---
sidebar_position: 13
---

# Claimed MOVE values

A mod that gives a weapon or an animal its own animation set copies an existing set onto a value the
game does not use (see [Adding a weapon, as fragments](../file-formats/move.md#adding-a-weapon-as-fragments)).
Two mods on the same value ship the same fragment files, and the later one wins. This page lists every
value our mods hold. Take one that is free and add your row.

## `EquippedWeapon` and `DesiredWeapon` (channels 17 and 18)

A weapon archetype's `CFCXWeapon.iAnimationValue` picks the value. Retail uses 0-43
([the list](../file-formats/move.md#equippedweapon--the-weapon-ceiling)).

| Value | Mod | What it animates | Copied from |
|---:|---|---|---|
| 44 | Inventory Overhaul | the notebook | 9, the map |
| 45 | Map Overhaul | the folded map | 9, the map |

## `AnimalSpecies` (channel 27)

An animal archetype's `CAnimal.selAnimalSpecies` picks the value. Retail uses 0-6: Gazelle 0, Zebra 1,
Wildebeest 2, CapeBuffalo 3, Goat 4, Chicken 5, Crocodile 6
([animals](../engine-internals/animals.md)).

| Value | Mod | What it animates | Copied from |
|---:|---|---|---|
| 7 | Wildlife Overhaul | hyena | 4, the goat |
| 8 | Wildlife Overhaul | snake | 4, the goat |
| 9 | Wildlife Overhaul | ostrich | 4, the goat |
| 10 | Wildlife Overhaul | lion | 4, the goat |
| 11 | Wildlife Overhaul | crocodile | 4, the goat |
| 12 | Wildlife Overhaul | leopard | 4, the goat |
| 13 | Wildlife Overhaul | bushpig | 4, the goat |
| 14 | Wildlife Overhaul | dog | 4, the goat |
| 15 | Wildlife Overhaul | baboon | 4, the goat |
| 16 | Wildlife Overhaul | tortoise | 4, the goat |
| 17 | Wildlife Overhaul | crab | 4, the goat |
| 18 | Wildlife Overhaul | vulture | 4, the goat |
