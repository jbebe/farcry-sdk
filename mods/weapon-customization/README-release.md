# Weapon Customization

Fire modes, a suppressor, a laser and sights for the guns you carry in Far Cry 2, bought from the arms
dealer and fitted on one key. The parts go only on the guns you carry: soldiers' guns and guns on the
ground carry none. It adds no gun and renames none.

- **Fire mode.** A new control, on middle mouse by default, switches the gun in hand between full auto
  and single shots, or between burst and single shots on the M16. Each gun keeps its own mode. The bullet icon beside the ammo
  count shows the mode: four bullets for full auto, three for a burst, one for single shots. You can
  rebind it in Options > Controls, under Weapons. It has no controller button.
- **Accessory selector.** Hold reload for a moment with a gun that has something to change. You hold
  the gun up to look at it, and keys 1, 2 and 3 fit or take off the suppressor, the laser and the next
  sight. The game's hint at the top of the screen names the keys the gun takes. A tap of reload still
  reloads. Aiming, firing, sprinting or changing guns closes the selector.
- **Suppressor.** Shots sound quieter and show no muzzle flash, and soldiers hear them only close by, as
  they hear the game's own silenced guns.
- **Laser.** A dot shows where the gun points, and your shots follow the barrel. It is off while you
  aim, and dimmer by day.
- **Sights.** Key 3 steps through the iron sights, a holo sight and a scope the gun can take. Guns
  bought from the armory come bare, on iron sights. Guns from soldiers or the ground keep the scope they
  came with, and key 3 takes it off and puts it back.
- **Kits from the arms dealer.** The suppressor, holo sight, laser and scope kits are on the
  Equipment tab, each once as a NATO kit and once as a Warsaw Pact kit, for the AK-47, PKM and
  Dragunov. One kit fits every gun of its side. The suppressor kits are on sale from act 2, the rest
  from act 1. The NATO scope kit fits the AR-16's and M1903's own scope and the AR-16's scope on the FN
  FAL, G3KA4 and M249, and the Warsaw Pact one the Dragunov's scope. Fire modes, iron sights and the
  scope a gun came with are free.

## Requirements

- **FCSE 1.5.0 or later**, on Far Cry 2 1.03 (Steam or GOG).
- **Aiming Overhaul 1.6.1 or later**, which draws the sights and the laser.
- **JackAll 1.10.0 or later, or Vortex**, to install it.
- **DirectX 9**, set in Options > Display > DirectX Version. The scopes, holo dots and laser dots only
  show on DirectX 9, so on DirectX 10 the selector offers no holo sight and no AR-16 scope for another gun.

## Installing

This archive is a JackAll layer: `mods\` at its root is game data, `plugins\` is the FCSE plugin.

```
jackall-cli mod build   --game "C:\Games\Far Cry 2" --layer weapon-customization.zip
jackall-cli mod restore --game "C:\Games\Far Cry 2"
```
