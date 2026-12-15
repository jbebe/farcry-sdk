---
sidebar_position: 12
---

# Weapon customization

**Status:** designed 2026-12-13, built 2026-12-14. The mod is `mods/weapon-customization`: an FCSE
plugin plus a data layer, and it requires Aiming Overhaul, which draws the sights and the laser. The fire
modes are played and approved; the suppressors, the sights, the laser and the selector's inspect pose
are seen in game in scripted runs and wait for the user's play.

## The goal

- **The player's own guns take a few real changes**: a fire mode, a suppressor, a laser pointer and a
  sight, chosen on one key, and the SPAS-12's stock unfolded.
- **Nothing else in the game changes**: no gun is added or renamed, so missions, shops, enemies' kits and
  saves see the stock game, and enemies' guns keep their stock look.

## Decisions

All dated 2026-12-13.

- **One new rebindable key.** A tap changes the fire mode, with a click. Held for 2 seconds it opens the
  accessory selector: the gun comes up to an inspect position, in real time, and 1 (suppressor),
  2 (laser) and 3 (sight) cycle the options. The selector closes on the key again, aiming, firing,
  sprinting, reloading or switching guns.
- **Always available**, nothing to buy.
- **A setup belongs to the gun type**: every AK the player holds wears their AK setup, through drops,
  armory swaps and saves.
- **Real-world only**: fire modes the real selector has, a suppressor where the real gun took one.
- **The suppressor changes the sound only** for now: the game's own suppressed shots, the MP5 SD's for
  automatics and the 6P9's for single-shot guns. The AI hears it as before; the flash moves to the can's
  end.
- **Key 2 is a red laser pointer** on the side of the gun, its body Far Cry 3's short suppressor tube.
  The dot is where the barrel points, and while the laser is fitted the shots leave along the barrel. The
  dot is a red light of the engine's own, lighting the first thing in its way, grass blades too, but
  kept off trees, with a glare of at least 5 px, washed out by bright sun beyond a few dozen metres,
  at full strength out to 20 m and dimmer past it; the beam is very faint, day and night (2026-12-14:
  the dot was too small and floated over grass, the beam too strong; only a very strong laser leaves a
  visible trail; the dot did not fade with distance; trees near it turned red, as the game lights a
  whole tree with any light touching it, and the dot drawn alone looked worse than the light).
- **Key 3 is the sight, in order of zoom**, and only what fits the gun: no M1903 with a holo, no AR-16
  with a PSO.
  - Dragunov: iron sights, then its own PSO.
  - M1903, AS50: their own scope only; their models have no iron sights, as the real M1903A4 had none.
  - AR-16: iron sights, the holo, then its own carry-handle scope.
  - AK-47: iron sights, the holo, then the Dragunov's PSO-1 on its side rail.
  - FAL, G3, M249: iron sights, the holo, then the AR-16's carry-handle scope on a mount.
  - MP5, USAS-12, SPAS-12, Ithaca 37: iron sights, then the holo.
  - PKM: iron sights, then the holo over the bore on a rail on the feed cover, lifting with the cover
    on a reload; no scope (the user's picks 2026-12-14: a sight beside the cover is not how a real
    PKM's sits).
- **Accessories by what a mercenary could have fitted in 2008** (2026-12-14). The militias carry the
  Jackal's recirculated stock bare; the player and the mercenaries buy through dealers, so Western optics
  and lasers are believable on their guns, and Soviet ones more so. So the AK's 4x scope is the PSO-1 its
  side rail takes rather than a Western scope, no 4x scope goes on a 9 mm gun, the FAL and G3 keep the
  can, rare on a battle rifle but real, and the M1903's stands (the Maxim silencer was made for it).
  Every gun the player can carry was weighed: the PKM and the Ithaca 37 take the holo and the laser, as
  the M249 and the SPAS-12 do; the Makarov (no rail), the 6P9 and the DLC's silenced shotgun (a can
  built in), the sawed-off, the launchers (their own sights), the flare gun, the mortar, the
  flamethrowers, the crossbow and the dart rifle take nothing.
- **No weapon light and no under-barrel grenade launcher** (the user, 2026-12-14).
- **Pistols take a laser only** (2026-12-14), on the Desert Eagle and the Star .45, clamped to the
  trigger guard as pistol lasers were by then; the Makarov has no rail. No suppressor: the 6P9 is the
  game's suppressed pistol, bought in its shop.
- **The holo is Far Cry 3's rectangular-window sight** with a red dot, at no zoom. A ring around the
  dot was dropped: the user wanted a plain red dot (2026-12-14).
- **Models come from Far Cry 3** where Far Cry 2 has none (the holo, the Uzi's and MAC-10's can, the
  laser's body), brought over as Wildlife Overhaul's animals were. The rifles' can is the DLC silenced
  shotgun's, painted black (2026-12-14: the Far Cry 3 tube looked too small on a rifle).
- **The stocks are no option**: the SPAS-12's is unfolded whenever the player holds one; other
  people's keep the folded model. The Uzi's and the MAC-10's are unfolded in their models already.
- **No extras** in the first version.
- **Removing the mod mid-playthrough is left alone** (2026-12-14): a gun saved with the holo or the
  laser keeps the Aiming Overhaul settings they put on it, so its dot can still show.

## How it is built

- **A gun's model parts are its permutations.** The archetype lists the parts of its `.xbg` it draws,
  and each gun keeps its own shown flag per part, set through one engine function. Attachments are added
  as parts of each gun's model and listed on its existing archetypes; a hook keeps them hidden on every
  gun but the player's, and shows the player's gun what its setup has. The pieces the stock models have
  welded into the gun body (the sniper scopes, the AR-16's carry-handle scope, the folded stocks) are cut
  out into parts of their own, shown by default.
- **Fire modes are the rounds one trigger pull fires**, set for the player's gun alone, as the AR-16's
  burst already is; the gun's automatic sounds keep working.
- **Zoom, scope view and eye height are values on the player's gun instance**, untouched on anyone else's.
  Where each sight's eye line, holo window, laser and can's end sit is data on the gun's archetype, in
  model space, which Aiming Overhaul reads to draw the holo's reticle, the AR-16 scope's lens on the
  other rifles and the laser's dot and beam.
- **The selector reads the physical keys 1 to 3** while it is open and swallows the weapon-slot
  controls, so it works whatever those keys are bound to.

## Ideas

- The suppressor's effect on the AI's hearing and on the flash, later.
