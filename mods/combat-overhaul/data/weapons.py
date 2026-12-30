"""Write the layer's weapon data: every bullet as lethal as its real round, from any shooter.

- Each gun's weapon properties: its bullet's impact level the one nearest the damage its round's muzzle
  energy gives, the soldiers' damage curves gone, and no close-range bonus on any difficulty.
- Each gun's archetype: its round as real figures, FCSE entity data any mod may read, as for the kick
  a round gives:

      Cartridge.Name            the round, as "7.62x39 mm"
      Cartridge.BulletMass      one projectile, in grams
      Cartridge.MuzzleVelocity  in metres per second, from this gun's barrel
      Cartridge.Projectiles     how many one round fires: a buckshot shell's pellets, 1 otherwise
      Cartridge.MuzzleEnergy    the whole round's, in joules

  and, for the guns in BODY_HITS, what the plugin multiplies the player's hit on anyone by:

      CombatOverhaul.PlayerDamage

- gamemodesconfig.xml's DefaultCountersService block, as a fragment: the single-player hit locations,
  which scale every hit on anyone but the player: a head hit kills.
Each archetype fragment is copied whole out of a decoded entity library with only those values changed
or FCSE's entity data component added, so JackAll merges it field by field with any other mod's copy.
Multiplayer (.Multi) archetypes are left alone, and so are guns that fire no bullet: launchers, the dart
rifle, the crossbow, the flare gun and the machetes.

    jackall-cli fcb decode <world1 entitylibrary.fcb> -o world1.xml
    jackall-cli fcb decode <world2 entitylibrary.fcb> -o world2.xml
    jackall-cli fcb decode <dlc1 entitylibrary.fcb> -o dlc1.xml
    jackall-cli fcb decode <tmpla entitylibrary.fcb> -o tmpla.xml
    python data\\weapons.py world1.xml world2.xml dlc1.xml tmpla.xml <engine\\gamemodes\\gamemodesconfig.xml>

The libraries are the campaign's, worlds\\world{1,2}\\generated\\entitylibrary.fcb and
downloadcontent\\dlc1\\generated\\entitylibrary.fcb, and tmpla's, worlds\\tmpla\\generated\\entitylibrary.fcb,
whose guns DevTools' test range copies into its own library; tmpla's fragments are written for that
library, worlds\\testrange. tmpla's and gamemodesconfig.xml are patch.dat's.
"""
import math
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "..", "scripts"))
from entity_fragments import (add_entity_data, block, fragment_path, has_object, lookup, object_lines, prototypes,
                              write)

LAYER = os.path.join(HERE, "..", "layer", "mods")
LIBRARIES = (
    ("worlds", "world1", "generated", "entitylibrary.fcb"),
    ("worlds", "world2", "generated", "entitylibrary.fcb"),
    ("downloadcontent", "dlc1", "generated", "entitylibrary.fcb"),
    ("worlds", "testrange", "generated", "entitylibrary.fcb"),
)
# The block of gamemodesconfig.xml holding the single-player hit locations, as a fragment JackAll merges.
COUNTERS = "DefaultCountersService"
GAME_MODES = os.path.join(LAYER, "engine", "gamemodes", "gamemodesconfig.xml", COUNTERS + ".xml")

# Each round: one projectile's mass in grams, and how many one round fires.
BUCKSHOT = "12 gauge 00 buckshot"
ROUNDS = {
    "9x18 mm Makarov": (6.1, 1),
    "9x19 mm Parabellum": (8.0, 1),
    ".45 ACP": (15.0, 1),
    ".50 Action Express": (19.4, 1),
    "5.56x45 mm NATO": (4.0, 1),
    "7.62x39 mm": (7.9, 1),
    "7.62x51 mm NATO": (9.5, 1),
    "7.62x54 mmR": (9.6, 1),
    ".30-06 Springfield": (9.7, 1),
    ".50 BMG": (42.0, 1),
    BUCKSHOT: (3.5, 9),
}
# Each gun, as its archetype is named under weapons, DLC1Weapons and WeaponProperties, with its
# variants: its round and muzzle velocity in metres per second. The mounts name their gun.
GUNS = {
    "Secondary.Makarov": ("9x18 mm Makarov", 315),
    "Secondary.SilencedMakarov_6P9": ("9x18 mm Makarov", 290),
    "Secondary.Star45": (".45 ACP", 255),
    "Secondary.MAC10": (".45 ACP", 280),
    "Secondary.Uzi": ("9x19 mm Parabellum", 390),
    "Secondary.DesertEagle": (".50 Action Express", 470),
    "Primary.MP5": ("9x19 mm Parabellum", 400),
    "Primary.AK47": ("7.62x39 mm", 715),
    "Primary.M16": ("5.56x45 mm NATO", 948),
    "Primary.FNFAL": ("7.62x51 mm NATO", 840),
    "Primary.G3KA4": ("7.62x51 mm NATO", 720),
    "Primary.Dragunov": ("7.62x54 mmR", 830),
    "Primary.AS50": (".50 BMG", 850),
    "Primary.Ithaca": (BUCKSHOT, 400),
    "Primary.SPAS12": (BUCKSHOT, 400),
    "Primary.USAS12": (BUCKSHOT, 400),
    "Special.M1903": (".30-06 Springfield", 853),
    "Special.M249_Saw": ("5.56x45 mm NATO", 915),
    "Special.PKM": ("7.62x54 mmR", 825),
    "Special.M2": (".50 BMG", 887),
    "MountedWeapons.M249_Mounted": ("5.56x45 mm NATO", 915),
    "MountedWeapons.M2_Mounted": (".50 BMG", 887),
    "DLC1.SawedOffShotgun": (BUCKSHOT, 350),
    "DLC1.SilencedShotgun": (BUCKSHOT, 330),
}
PROPERTIES_ROOT = "WeaponProperties"
ROOTS = ("weapons", "DLC1Weapons", PROPERTIES_ROOT)

# One projectile's damage per square root of its muzzle energy in joules: at a hit location's 1, two hits
# from a 9x18 mm Makarov drop a soldier of 250 health, one from a rifle.
DAMAGE_PER_ROOT_JOULE = 7.3
# The health a stim level takes, the knots of the game's Curves.StimEffectCurves.OldDamageHealth.
DAMAGE_CURVE = ((0.0, 0.0), (9.03, 47.0543), (18.0236, 100.032), (24.0103, 201.831), (28.0165, 399.253),
                (29.9966, 999.758), (32.0055, 1604.11))
LEVELS = range(1, 33)
# The soldiers' damage curves a gun's properties name, by visibility.
AI_CURVES = ("archDamageMultiplierVisibleCurve", "archDamageMultiplierNotVisibleCurve")
# The single-player hit locations' multipliers, from the game's head 6, torso 1, arms 1, the rest 0.5: a head
# hit kills, four AK-47 hits to the body or six to an arm do, and two to a leg down him.
HIT_LOCATIONS = {"Head": "100.0", "Torso": "0.165", "Arms": "0.105", "Legs": "0.3", "Hands": "0.105", "Feet": "0.3"}

# The body hits from the player that drop a soldier, for the guns whose round's own count gives way to how
# special the gun is: its price, when it is sold and the rounds carried. A shotgun's are pellets, of the 7
# the game fires a shell.
BODY_HITS = {
    "Secondary.DesertEagle": 3,
    "Primary.M16": 4,
    "Primary.FNFAL": 3,
    "Primary.Dragunov": 2,
    "Primary.Ithaca": 10,
    "Primary.SPAS12": 10,
    "Primary.USAS12": 10,
    "Special.M1903": 2,
    "Special.M249_Saw": 4,
    "Special.PKM": 3,
    "MountedWeapons.M249_Mounted": 4,
    "DLC1.SawedOffShotgun": 11,
    "DLC1.SilencedShotgun": 11,
}
# The guns whose body hit from the player kills by the game's own rule for them, a torso severity of 4.
BODY_KILLS = ("Primary.AS50",)
PLAYER_DAMAGE = "CombatOverhaul.PlayerDamage"
# The health between a soldier's 250 and the 50 he drops below, and how far past it those hits take him.
DROP_HEALTH = 250.0 - 50.0
OVERSHOOT = 1.04


def projectile_energy(round_name, velocity):
    return 0.5 * ROUNDS[round_name][0] / 1000.0 * velocity * velocity


def curve_damage(level):
    (x0, y0), (x1, y1) = next((a, b) for a, b in zip(DAMAGE_CURVE, DAMAGE_CURVE[1:]) if level <= b[0])
    return y0 + (y1 - y0) * (level - x0) / (x1 - x0)


def nearest_level(damage):
    return min(LEVELS, key=lambda level: abs(curve_damage(level) - damage))


def impact_level(round_name, velocity):
    return nearest_level(DAMAGE_PER_ROOT_JOULE * math.sqrt(projectile_energy(round_name, velocity)))


def muzzle_energy(round_name, velocity):
    return ROUNDS[round_name][1] * projectile_energy(round_name, velocity)


def torso_damage(round_name, velocity):
    return curve_damage(impact_level(round_name, velocity)) * float(HIT_LOCATIONS["Torso"])


def player_damage(round_name, velocity, hits):
    """What the player's hit is multiplied by for `hits` of them on the body to drop a soldier."""
    return round(DROP_HEALTH * OVERSHOOT / hits / torso_damage(round_name, velocity), 4)


def player_factor(gun):
    """The gun's player_damage, 1 for a gun whose round's own count stands."""
    return player_damage(*GUNS[gun], BODY_HITS[gun]) if gun in BODY_HITS else 1.0


def body_hits(gun, factor=1.0):
    """The body hits from the gun that drop a soldier, each multiplied by `factor`."""
    return math.floor(DROP_HEALTH / (torso_damage(*GUNS[gun]) * factor)) + 1


def entity_data(round_name, velocity, hits):
    data = {"Cartridge.Name": round_name, "Cartridge.BulletMass": ROUNDS[round_name][0],
            "Cartridge.MuzzleVelocity": float(velocity), "Cartridge.Projectiles": ROUNDS[round_name][1],
            "Cartridge.MuzzleEnergy": round(muzzle_energy(round_name, velocity), 1)}
    if hits:
        data[PLAYER_DAMAGE] = player_damage(round_name, velocity, hits)
    return data


def set_in(block, kind, name, value):
    """Sets every value `name` inside the one object of this type, if the archetype has one."""
    if not has_object(block, kind):
        return
    first, last, _ = object_lines(block, kind)
    pattern = re.compile(r'(<value name="%s" type="[^"]+">)[^<]*(</value>)' % name)
    for i in range(first, last):
        block[i] = pattern.sub(lambda m: m.group(1) + value + m.group(2), block[i])


def edit_properties(block, round_name, velocity):
    level = str(impact_level(round_name, velocity))
    # The second is a shotgun's, for its pellets off the centre of its spread.
    for stim in ("Stim_ImpactDamage", "Stim_ImpactDamageSecondary"):
        set_in(block, stim, "nLevel", level)
    set_in(block, "RangeMultipliers", "iMultiplier", "0")
    for curve in AI_CURVES:
        set_in(block, "AICurve", curve, "")


def hit_locations(text):
    """The counters block of gamemodesconfig.xml, alone, with the hit locations set."""
    start, end = block(text, "<%s>" % COUNTERS, "</%s>" % COUNTERS)
    text = text[start:end]
    start = text.index("<HitLocations>")
    end = text.index("</HitLocations>", start)
    section = text[start:end]
    for part, multiplier in HIT_LOCATIONS.items():
        section, count = re.subn(r'(<%s multiplier=")[^"]*(")' % part, r"\g<1>%s\2" % multiplier, section)
        assert count == 1, part
    return text[:start] + section + text[end:]


def write_hit_locations(retail):
    """Writes the hit locations' fragment from the retail gamemodesconfig.xml."""
    with open(retail, encoding="utf-8", newline="") as handle:
        text = hit_locations(handle.read())
    os.makedirs(os.path.dirname(GAME_MODES), exist_ok=True)
    with open(GAME_MODES, "w", encoding="utf-8", newline="") as handle:
        handle.write(text)
    print(os.path.relpath(GAME_MODES, LAYER))


def main(paths, game_modes):
    written = 0
    for path, library in zip(paths, LIBRARIES):
        with open(path, encoding="utf-8") as handle:
            lines = handle.read().splitlines()
        for name, start, end in prototypes(lines):
            root, _, relative = name.partition(".")
            if root not in ROOTS or ".Multi" in name:
                continue
            found = lookup(relative, GUNS)
            if found is None:
                continue
            block = lines[start:end]
            if root == PROPERTIES_ROOT:
                edit_properties(block, *found)
            else:
                add_entity_data(block, entity_data(*found, lookup(relative, BODY_HITS)))
            if block == lines[start:end]:
                continue
            out = fragment_path(LAYER, library, name)
            write(out, block)
            written += 1
            print(os.path.relpath(out, LAYER))
    write_hit_locations(game_modes)
    print("%d fragments" % written)
    for name, (round_name, velocity) in GUNS.items():
        level = impact_level(round_name, velocity)
        factor = player_factor(name)
        print("%-32s %-20s level %2d, %4.0f health; %2d body hits, the player's x%.4f, %2d"
              % (name, round_name, level, curve_damage(level), body_hits(name), factor,
                 1 if name in BODY_KILLS else body_hits(name, factor)))


if __name__ == "__main__":
    main(sys.argv[1:5], sys.argv[5])
