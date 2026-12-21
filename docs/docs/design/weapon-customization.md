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
  sight, chosen on the game's own reload and use keys, and the SPAS-12's stock unfolded.
- **The accessories are bought from the arms dealer**, as the game's own add-ons are.
- **Nothing else in the game changes**: no gun is added or renamed, so missions, enemies' kits and saves
  see the stock game, the shop only gains the accessories, and enemies' guns keep their stock look.
- **A suppressed gun shows no muzzle flash and no flash of light** (the user, 2026-12-18: "make it
  realistic"): a suppressor hides the flash; the faint first-shot flash of a real can is left out.
- **For the player's first-person view only** (the user, 2026-12-18): a gun in an NPC's hands, on the
  ground or in the shop keeps its stock look, and a part needs to be seen only up close.

## Decisions

All dated 2026-12-13.

- **One new rebindable key.** A tap changes the fire mode, with a click. Held for 2 seconds it opens the
  accessory selector: the gun comes up to an inspect position, in real time, and 1 (suppressor),
  2 (laser) and 3 (sight) cycle the options. The selector closes on the key again, aiming, firing,
  sprinting, reloading or switching guns.
- **Always available**, nothing to buy.

Dated 2026-12-15, replacing the one key above (the user: with no feedback for the hold it felt like a mod
bolted on, not part of the game's interface):

- **No key of its own.** Held for a second, reload changes the fire mode, with the click; on a gun with
  modes a tap reloads as the key is let go. Use, pressed with nothing in reach to use, opens the
  selector, and use again closes it.
- **The selector's keys are named in the game's floating tutorial hint**, at its stock place at the top
  centre, only the keys the gun takes ("Key 2: laser   Key 3: optics"), gone when it closes. No hint
  elements on the gun: a 2008 game would not have them. No new layout or position either: the stock
  bottom-of-screen prompt strip exists only in menus and message boxes, never in play.
- **A setup belongs to the gun type**: every AK the player holds wears their AK setup, through drops,
  armory swaps and saves.
- **Real-world only**: fire modes the real selector has, a suppressor where the real gun took one.
- **A suppressed gun sounds and is heard as the game's own suppressed guns**: the MP5 SD's shots for
  automatics and the 6P9's for single-shot guns, and soldiers hear it only as near as they hear those,
  within 5 m and 2.5 m (the user, 2026-12-21: "1 b"). The MAC-10, heard within only 3 m in the stock
  game, keeps that (the user, 2026-12-21: "2 b").
- **The suppressor changes how far a shot is heard, nothing else in the AI** (the user, 2026-12-21:
  "3 a", "CO is the real AI rebraining mod"): how a soldier reacts to a shot he hears, and to a bullet
  that lands near him or passes him, is the game's or Combat Overhaul's.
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
  - Dragunov: iron sights, then its own PSO; no can (the user, 2026-12-18), its rear sight from the user's own model.
  - M1903: the original Springfield's iron sights, then its own scope (the model is the scoped M1903A4, which has no irons, so the leaf rear sight and the front blade are built for it).
  - AS50: its own scope only, a single non-customizable weapon.
  - AR-16: iron sights, the holo, then its own carry-handle scope.
  - AK-47: iron sights, the holo, then the Dragunov's PSO-1 on its side rail.
  - FAL, G3, M249: iron sights, the holo, then the AR-16's carry-handle scope on a mount.
  - MP5, SPAS-12, Ithaca 37: iron sights, then the holo.
  - USAS-12: its iron sights only (the user, 2026-12-18).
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

Dated 2026-12-15, replacing "always available" above (the user: the accessories have to follow the game's
rules, as its makers would have added them):

- **Bought from the arms dealer as eight items, one per accessory and mount**, each once for the Soviet
  guns and once for the NATO ones, as a bandolier covers a group of guns: suppressor, holo sight, laser
  and scope mount. Soviet guns are the AK-47 and the PKM (the Dragunov has nothing to buy); every other
  gun that takes something is NATO.
  - Soviet suppressor: the AK-47; NATO: the FAL, G3, AR-16, Uzi, MAC-10 and M1903.
  - Holo sight: the AK-47 and PKM; the FAL, G3, AR-16, MP5, M249 and the three shotguns.
  - Laser: as the holo, plus the Uzi, MAC-10, Desert Eagle and Star .45 on the NATO side.
  - Scope mount: the PSO-1 on the AK-47; the AR-16's scope on the FAL, G3 and M249.
- **On the shop's Equipment tab**, after the weapon crates, priced as the bandoliers: laser 7 diamonds,
  holo sight 10, suppressor 12, scope mount 15. All from act 1 but the NATO scope mount, which comes with
  the AR-16 in act 2. No gun has to be bought first, no picture (the stock Equipment rows have none) and
  no "new items" notice.
- **What is free**: the fire modes, the iron sights, a gun's own scope (the Dragunov's PSO, the
  AR-16's) and the SPAS-12's stock.
- **Green on Soviet guns, red on NATO ones**, the holo's dot and the laser, as Aiming Overhaul's tracers.
- **Enemies' guns stay bare**, so there is nothing to take off them; a picked-up gun wears what was
  bought for its kind, as a manual works on every gun of its type.
- **Use with nothing to change does nothing**, as stock; the hint names only the keys bought or free.

Dated 2026-12-18, the AK-47's scope:

- **The AK-47 takes no scope** (the user: "just drop the pso, we dont need the m16 scope"): its sights are
  the irons and the holo, the Dragunov's PSO-1 on a side rail is gone and the AR-16's scope is not put in
  its place. The shop's Soviet scope mount goes with it, seven items left; the Dragunov keeps its own PSO.
  This replaces the AK's PSO-1 above.

Dated 2026-12-19, the rebuilt models:

- **The five rebuilt models (SPAS-12, AR-16, Dragunov, M1903, AK-47) replace the game's own model in place**
  (the user: "1. a", "we need to keep the game's loaded size small, not the mod's zip. technically we need
  to keep both small"), so one model per gun is ever loaded. This replaces the rule that every gun but the
  player's draws the stock model: a soldier's, dropped, shop or pickup gun now shows the user's mesh edits
  (the AK-47's lower sight tops, the Dragunov's raised leaf), and nothing else of the mod.

Dated 2026-12-15, the fire mode seen and the sidearms' pose:

- **The weapon panel's bullet icon shows how the weapon fires**, on every weapon: the stock four bullets
  for full auto, three for a burst, one for a round a pull, the launchers, crossbow and dart rifle
  included. The three and the one are cut from the stock icon in the HUD's package, no new art (the
  user's picks: "1 a", every gun its real mode "2 b").
- **The switch brings the HUD up as R does**: ammo, health, syringes and grenades, fading as stock
  ("3 b"), so the change is seen.
- **Pistols and one-handed guns turn in the hand** in the selector: the Desert Eagle, Star .45, Uzi
  and MAC-10 turn about the right hand, which stays on its side, with no lift toward the eye; the
  rifles keep their pose across the view (the user: the whole right hand curved to the left).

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
- **"Nothing in reach" is the game's own interaction monitor** on the player, the one the HUD's hand
  prompt and the stock use read, so the selector opens exactly where a use would do nothing.
- **The hint is the stock floating tutorial box**, called through the game's Lua as its tutorial scripts
  call it, with one string per set of keys a gun takes, in every language. It stays off while the
  game shows a tutorial hint of its own, as the game shows one at a time.

- **What is bought is the game's own record**: the shop keeps the name of every item bought in the
  player's wallet, which the save carries, and the plugin reads it. A setup is the choice saved on the
  player and what is bought; a choice whose item is not bought shows as off, and comes back when it is.
- **The eight items are plain shop data**: `category="equipment"` is all the shop matches, and an item
  without a bonus plan is bought, charged and recorded with no other effect.
- **A suppressed gun's copy of its fire properties also takes the donor's muzzle stims**, the Bang
  soldiers hear a shot by, so the hearing follows the sound with no hook of its own.
