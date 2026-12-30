# Changelog

Notable changes to Weapon Customization, loosely following
[Keep a Changelog](https://keepachangelog.com/en/1.0.0/).

## [1.2.1] - 2026-12-30

### Fixed
- **No sights that cannot be drawn.** On DirectX 10 a holo sight had no dot and the AR-16's scope on
  another gun was black. The selector now leaves both out there, and a gun that wore one is back on the
  sight it came with until the game runs on DirectX 9. Needs Aiming Overhaul 1.6.1.
- **The AR-16's scope on another gun with Aiming Overhaul's Scope in the glass off.** The gun vanished
  as you aimed. Needs Aiming Overhaul 1.6.1.
- **The gold AK-47's holo sight had no dot.** Needs Aiming Overhaul 1.6.1.

## [1.2.0] - 2026-12-21

### Changed
- **Soldiers hear a suppressed gun as they hear the game's own suppressed guns**: within 5 m for the
  automatics, as the MP5 SD, and 2.5 m for the M1903, as the 6P9, instead of the gun's full range (75 m
  for an AK-47). A bullet that lands near a soldier or passes him still gives you away.

## [1.1.0] - 2026-12-21

### Changed
- **The dealer's parts are kits, priced to be saved up for.** Each is named a kit, such as the NATO
  Suppressor Kit, as one purchase fits every gun of its side. In diamonds, NATO / Warsaw Pact: a
  suppressor kit for 60 / 45, on sale from act 2; a holo sight kit for 35 / 20, a laser kit for 20 / 12
  and a scope kit for 40 / 12, from act 1. A NATO kit costs more as it fits more guns. What you already
  bought stays yours.

## [1.0.0] - 2026-12-21

### Added
- **Irons come up as fast as a rifle's**: on the Dragunov, the M1903 and the AR-16 the iron sights raise in the
  time of an iron-sight rifle (0.2 s instead of 0.4, 0.35 and 0.3), so they pay off at close range; the
  scope keeps its slower raise.
- **The AK-47's iron sights remodelled**: the rear sight's and the front post's tops are about 1.5 mm lower on
  the AK-47, soldiers' and dropped ones included (the gold AK-47 keeps its stock sights).
- **Accessories from the arms dealer**: eight new items at the end of the shop's Equipment tab, each
  accessory once for the Soviet guns (AK-47, PKM, Dragunov), sold as Warsaw Pact, and once for the NATO ones: a
  suppressor for 12 diamonds, a holo sight for 10, a laser for 7 and a scope for 15, all on sale from act 1.
  The NATO scope fits the AR-16's and the M1903's own scope and the AR-16's scope on the FN FAL, G3KA4 and
  M249; the Warsaw Pact one fits the Dragunov's PSO. What you have bought fits every gun of its kind you carry
  and goes into your save; soldiers' guns carry none. Fire modes, iron sights, the SPAS-12's stock and the scope
  a gun came with cost nothing.
- **Fire modes on their own control**: a new rebindable control, Fire mode, middle mouse by default, changes
  the fire mode of the gun in hand, with its click: auto or semi for the AK-47, FN FAL, G3KA4, MP5, USAS-12,
  Uzi and MAC-10, burst or semi for the M16. Each gun keeps its own mode, saved with the game. The switch brings the HUD up
  as reload does, so you see it.
- **The fire mode in the HUD**: the bullet icon beside the ammo count shows how the weapon in hand
  fires, four bullets for full auto, three for a burst and one for a round a pull, on every weapon.
- **An accessory selector**, opened by holding the reload control for 0.4 s, on a gun with something bought
  or free to change; a tap of reload still reloads, as the control is let go. The game's own hint at the top of
  the screen names the keys, such as "Key 2: laser   Key 3: optics", unless one of the tutorial's hints is up.
  With Aiming Overhaul the gun comes up held across the view, its left side and top toward you, while it is
  open. Aiming, firing, sprinting or a gun switch closes it; reloading again, healing, a grenade, the map,
  the pause menu, Inventory Overhaul's notebook, or leaving or changing a passenger seat closes it too
  and still goes ahead.
- **A suppressor**, fitted or taken off with key 1 in the accessory selector, on the AK-47, FN FAL,
  G3KA4, M16, Uzi, MAC-10 and M1903. Only the player's guns wear it; shots sound like the MP5 SD's (the
  M1903's like the suppressed pistol's), with no muzzle flash and no flash of light. The rifles wear a
  black rifle can, 4.8 × 25 cm, shaped as the DLC silenced shotgun's, and the Uzi and MAC-10 a slimmer
  pistol-calibre tube, and the M1903 a slim 32 mm can ahead of its front sight. The can slides back over
  the gun's flash hider, as a real one does, up to its front sight. Each gun keeps its own, saved with the game.
- **A laser**, fitted or taken off with key 2 in the accessory selector, on the AK-47, FN FAL, G3KA4,
  AR-16, MP5, Uzi, MAC-10, M249, PKM, SPAS-12, USAS-12 and Ithaca 37, and clamped to the trigger
  guard on the Desert Eagle and the Star .45. Only the player's guns wear it; each gun keeps its own,
  saved with the game, and Aiming Overhaul draws its dot, green on the AK-47 and PKM and red on the
  others, and sends the shots along the barrel while it is on.
- **Sights**, stepped with key 3 in the accessory selector and saved with the game for each gun,
  each what a mercenary could have had fitted in 2008: the Dragunov's irons, its rear leaf raised to a
  notch the post sits level with, or its PSO; the AR-16's
  irons, a holo sight or its own scope; the AK-47's irons or a holo sight; irons, a holo sight or the AR-16's scope on the FN FAL, G3KA4 and M249; irons
  or a holo sight on the MP5, SPAS-12 and Ithaca 37 (the PKM takes only the laser). The holo sight is an open window with a lit dot,
  green on the AK-47 and red on the others, Aiming Overhaul drawing the dot, the dot in the middle
  of the window, and clamped straight onto the AR-16's and M249's own rails. Each sight sets the eye and field of view the gun is aimed
  with. A scope on another gun shows the zoomed world in its glass with the gun still in view, as
  Aiming Overhaul does for every scope, and the Dragunov's and AR-16's iron sights are tilted to their
  lines.
- **The AR-16's rear sight**: the M16A2's flip-up peep between two guard ears on the carry handle,
  with its windage drum on the right, where the gun's model had none once its scope was off. The
  player's AR-16 wears it with the irons and the holo sight and not under its scope; soldiers' and
  dropped ones keep the scope. The AR-16's scope on another gun keeps that gun's own movement.
- **The SPAS-12's stock unfolded** whenever the player holds one, turned back about its hinge with the
  shoulder rest swung down square, at every distance (the stock is cut out of each level of detail);
  soldiers' and dropped ones keep it folded.
- **The M1903 as the original Springfield**: the armory's M1903 comes up on iron sights, a flip leaf
  with a peep and a blade at the muzzle, and key 3 puts its own scope on once the NATO scope is bought;
  one taken from a soldier comes scoped and can take its scope off and put it back free.
- **Guns as they come**: a gun you take from a soldier or find on the ground comes as the game has it, the
  AR-16, Dragunov and M1903 with their scopes, and one bought from the armory comes bare, on iron sights with
  nothing fitted. A gun that came with its scope can take it off and put it back on key 3 without a scope
  mount. Each gun you carry keeps its own fire mode and accessories, so two of one kind can differ.
- **A small download**: the accessories are small parts files drawn on the game's own gun models, and
  only the five guns whose own mesh changes (SPAS-12, AR-16, Dragunov, M1903, AK-47) come as whole models,
  written over the game's own model so only one is ever loaded. Soldiers', dropped and shop guns show the
  stock gun apart from those mesh edits (the AK-47's lower sight tops, the Dragunov's raised sight leaf).
