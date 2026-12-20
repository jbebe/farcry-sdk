"""Write the layer's weapon archetype fragments: which guns fire tracers, how fast and how long their
streaks are, which fire Soviet rounds with green tracers, which scopes the plugin draws and how, which guns' breath can be held, what each weapon
weighs, which guns the game still takes the kick back on and which drop it, and each gun's own muzzle flash, the particle
systems data\\flashes.py writes.

Each fragment is a WeaponProperties or weapons archetype copied whole out of a decoded entity
library, with only the fields below changed or FCSE's entity data component added, so JackAll
merges it field by field with any other mod's copy and reports a clash on the same field.
Multiplayer (.Multi) archetypes are left alone.

    jackall-cli fcb decode <world1 entitylibrary.fcb> -o world1.xml
    jackall-cli fcb decode <world2 entitylibrary.fcb> -o world2.xml
    jackall-cli fcb decode <dlc1 entitylibrary.fcb> -o dlc1.xml
    jackall-cli fcb decode <tmpla entitylibrary.fcb> -o tmpla.xml
    python data\\fragments.py world1.xml world2.xml dlc1.xml tmpla.xml

The libraries are the campaign's, worlds\\world{1,2}\\generated\\entitylibrary.fcb and
downloadcontent\\dlc1\\generated\\entitylibrary.fcb, and patch.dat's worlds\\tmpla\\generated\\entitylibrary.fcb,
whose guns DevTools' test range copies into its own library; tmpla's fragments are written for that
library, worlds\\testrange.
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "..", "scripts"))
from entity_fragments import (add_entity_data, crc, fragment_path, has_object, lookup, object_lines, of, prototypes,
                              write)
import flashes

LAYER = os.path.join(HERE, "..", "layer", "mods")
LIBRARIES = (
    ("worlds", "world1", "generated", "entitylibrary.fcb"),
    ("worlds", "world2", "generated", "entitylibrary.fcb"),
    ("downloadcontent", "dlc1", "generated", "entitylibrary.fcb"),
    ("worlds", "testrange", "generated", "entitylibrary.fcb"),
)

# The belt-fed guns that keep their tracers, an archetype and its variants each, and one round in how
# many is a tracer, as their belts are linked; every other gun's are off.
TRACERS = {"Special.M249_Saw": 5, "MountedWeapons.M249_Mounted": 5, "MountedWeapons.M2_Mounted": 5,
           "Special.PKM": 4}
# A tracer's speed and its streak's longest length, in metres.
TRACER_SPEED = "350"
TRACER_LENGTH = "8"
# The tracer guns that fire Soviet rounds, whose tracers burn green; the rest fire NATO's, orange-red.
SOVIET_TRACERS = ("Special.PKM",)
SOVIET_TRACER_KEY = "AimingOverhaul.SovietTracer"
# The scopes whose picture the plugin draws in their lens, an archetype and its variants each, as the
# entity data src\scopes.h's Scope is read from; the plugin takes their iron-sight post effect and spread
# off while they are up (src\sight_effects.cpp). A reticle is an image under bin\plugins, which
# layer\plugins\ installs. The ocular lens's centre and radius are in the gun's model space, metres,
# measured on each model's nearest detail. A free scope is a short carbine scope the gun moves under on
# its own, where every other is held still to the eye.
RETICLES = "aiming-overhaul\\reticles\\"


def lens(reticle, x, y, z, radius, lit=0, free=False, tint=None):
    scope = {"Reticle": RETICLES + reticle, "ReticleLit": lit, "OcularX": x, "OcularY": y,
             "OcularZ": z, "OcularRadius": radius}
    if free:
        scope["Free"] = 1
    if tint:
        scope.update(zip(("TintR", "TintG", "TintB"), tint))
    return scope


SCOPES = {
    "Special.Dart_Rifle": lens("hunter.png", 0.0001, -0.0603, 0.1579, 0.0148),
    "Special.M1903": lens("hunter.png", -0.0078, 0.0599, 0.1311, 0.0156),
    "Primary.Dragunov": lens("pso.png", -0.0001, -0.0459, 0.1264, 0.0184),
    "Primary.AS50": lens("tactical.png", -0.0009, -0.0026, 0.2343, 0.0198),
    "Primary.M16": lens("holosight.png", 0.0047, -0.0123, 0.1705, 0.0121, lit=1, free=True,
                         tint=(0.80, 0.95, 0.78)),
    "Primary.MGL140": lens("holosight.png", 0.0, 0.1519, 0.2257, 0.0159, lit=1,
                           tint=(1.0, 0.80, 0.55)),
    # Left of the launcher's tube.
    "Special.Carl_Gustaf": lens("carlgm4.png", -0.0962, -0.0449, 0.1099, 0.0159),
    # The crossbow's model lies on its side: its up is -x.
    "DLC1.Crossbow": lens("hunter.png", -0.1205, -0.1144, 0.0, 0.0195),
}
SCOPE_KEY = "AimingOverhaul.Scope"
# The guns whose scope sways harder and whose breath can be held to steady it: the magnifying ones,
# not the holographic sights, nor the Carl Gustaf.
HOLD_BREATH = ("Special.Dart_Rifle", "Special.M1903", "Primary.Dragunov", "Primary.AS50",
               "DLC1.Crossbow")
HOLD_BREATH_KEY = "AimingOverhaul.HoldBreath"
# Each weapon's weight in the hands, loaded, in kilograms, an archetype and its variants each: how
# long it takes to come up after a sprint.
WEIGHTS = {
    "HandToHand": 0.7,
    "Secondary.Makarov": 0.8, "Secondary.SilencedMakarov_6P9": 1.1, "Secondary.Star45": 1.1,
    "Secondary.DesertEagle": 2.0, "Secondary.MAC10": 3.0, "Secondary.Uzi": 3.6,
    "Secondary.M79": 2.9, "Secondary.IED": 0.5,
    "Primary.AK47": 4.3, "Primary.FNFAL": 4.9, "Primary.G3KA4": 4.7, "Primary.M16": 4.0,
    "Primary.MP5": 3.4, "Primary.Ithaca": 3.6, "Primary.SPAS12": 4.4, "Primary.USAS12": 7.0,
    "Primary.MGL140": 6.0, "Primary.Dragunov": 4.7, "Primary.AS50": 14.0,
    "Special.Dart_Rifle": 3.5, "Special.M1903": 4.3, "Special.Flare_Gun": 0.8,
    "Special.M249_Saw": 10.0, "Special.PKM": 9.0, "Special.RPG7": 7.0, "Special.Carl_Gustaf": 10.0,
    "Special.Mortar": 10.0, "Special.LPO50": 8.0,
}
WEIGHT_KEY = "AimingOverhaul.Weight"
# The guns whose kick the game still takes back after a burst, the launchers, and the guns whose
# kick goes nowhere, neither into the aim nor climbing and coming back, the shotguns. Every other
# gun's kick stays in the aim.
RECOIL_RETURNS = ("Primary.MGL140", "Secondary.M79", "Special.RPG7", "Special.Carl_Gustaf",
                  "DLC1.Crossbow")
RECOIL_RETURNS_KEY = "AimingOverhaul.RecoilReturns"
RECOIL_DROPPED = ("Primary.Ithaca", "Primary.SPAS12", "Primary.USAS12", "DLC1.SawedOffShotgun",
                  "DLC1.SilencedShotgun")
RECOIL_DROPPED_KEY = "AimingOverhaul.RecoilDropped"

# The particle systems a gun's muzzle flash is, first and third person: its own, from data\flashes.py.
MUZZLE_FIELDS = ("psMuzzleParticlesId", "psMuzzleParticlesId_3rd")

PROPERTIES = "WeaponProperties."
WEAPONS = ("weapons.", "DLC1Weapons.")


def find_value(block, name, within=None):
    """The line of the one value of this name in the block, inside the object of type `within` if
    given."""
    first, last = 0, len(block)
    if within is not None:
        first, last, _ = object_lines(block, within)
    hits = [i for i in range(first, last) if '<value name="%s" ' % name in block[i]]
    if len(hits) != 1:
        raise SystemExit("%d values named %s" % (len(hits), name))
    return hits[0]


def get_value(block, name, within=None):
    return re.search(r">([^<]*)<", block[find_value(block, name, within)]).group(1)


def set_value(block, name, value, within=None):
    at = find_value(block, name, within)
    block[at] = re.sub(r">[^<]*<", ">%s<" % value, block[at], count=1)


def fires_tracers(block):
    """Whether the gun leaves tracers: it has a tracer texture, and a round in so many is one."""
    return (has_object(block, "BulletTracer")
            and get_value(block, "texTexture", "BulletTracer") != "FFFFFFFF"
            and get_value(block, "iFrequency", "BulletTracer") != "0")


def edit_properties(archetype, block):
    if fires_tracers(block):
        frequency = lookup(archetype, TRACERS) or 0
        if frequency:
            set_value(block, "fSpeed", TRACER_SPEED, "BulletTracer")
            set_value(block, "fLength", TRACER_LENGTH, "BulletTracer")
        set_value(block, "iFrequency", str(frequency), "BulletTracer")
    for field, system in zip(MUZZLE_FIELDS, lookup(archetype, flashes.NAMES) or ()):
        if system is not None:
            set_value(block, "text_" + field, system, "Particles")
            set_value(block, field, crc(system), "Particles")


def edit_weapon(archetype, block):
    data = {SCOPE_KEY + key: value for key, value in (lookup(archetype, SCOPES) or {}).items()}
    if of(archetype, HOLD_BREATH):
        data[HOLD_BREATH_KEY] = 1
    if of(archetype, RECOIL_RETURNS):
        data[RECOIL_RETURNS_KEY] = 1
    if of(archetype, RECOIL_DROPPED):
        data[RECOIL_DROPPED_KEY] = 1
    if of(archetype, SOVIET_TRACERS):
        data[SOVIET_TRACER_KEY] = 1
    weight = lookup(archetype, WEIGHTS)
    if weight is not None:
        data[WEIGHT_KEY] = weight
    if data:
        add_entity_data(block, data)


def main(paths):
    written = 0
    for path, library in zip(paths, LIBRARIES):
        with open(path, encoding="utf-8") as handle:
            lines = handle.read().splitlines()
        for name, start, end in prototypes(lines):
            if name.endswith(".Multi"):
                continue
            block = lines[start:end]
            if name.startswith(PROPERTIES):
                edit_properties(name[len(PROPERTIES):], block)
            elif name.startswith(WEAPONS):
                edit_weapon(name.split(".", 1)[1], block)
            if block == lines[start:end]:
                continue
            out = fragment_path(LAYER, library, name)
            write(out, block)
            written += 1
            print(os.path.relpath(out, LAYER))
    print("%d fragments" % written)


if __name__ == "__main__":
    main(sys.argv[1:5])
