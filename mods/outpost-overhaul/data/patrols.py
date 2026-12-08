"""Write the layer's patrol fragments: every road patrol of both worlds carries a soldier in each seat of
its vehicle, the Caucasian and the Nubian archetype in turn, of the faction the game puts the guard posts
and the convoys in.

Each fragment is a GhostPatrols.Patrols.* archetype copied whole out of a decoded entity library with
only its Passengers list replaced, so JackAll merges it field by field with any other mod's copy.
Convoys and mission patrols are left alone.

    jackall-cli fcb decode <world1 entitylibrary.fcb> -o world1.xml
    jackall-cli fcb decode <world2 entitylibrary.fcb> -o world2.xml
    jackall-cli fcb decode <tmpla entitylibrary.fcb> -o tmpla.xml
    python data\\patrols.py world1.xml world2.xml tmpla.xml

The libraries are the campaign's: worlds\\world{1,2}\\generated\\entitylibrary.fcb. tmpla's is the one
DevTools' test range copies, so its fragments are written for worlds\\testrange, for the two patrols the
range places only.
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "..", "scripts"))
from entity_fragments import fragment_path, object_lines, prototypes, write

LAYER = os.path.join(HERE, "..", "layer", "mods")
PATROLS = "GhostPatrols.Patrols."
# Each library's place in the layer and the patrols it gets, None for all of them.
LIBRARIES = (
    (("worlds", "world1", "generated", "entitylibrary.fcb"), None),
    (("worlds", "world2", "generated", "entitylibrary.fcb"), None),
    (("worlds", "testrange", "generated", "entitylibrary.fcb"),
     {PATROLS + "JeepWrangler", PATROLS + "Rover.M249_Mounted"}),
)

CREW = ("enemy_archetypes.Blue_Faction.Assault_Caucasian", "enemy_archetypes.Blue_Faction.Assault_Nubian")

def crew_list(seats):
    """The crew's archetypes, alternating from the first."""
    return [CREW[i % 2] for i in range(seats)]


def passenger_lines(indent, crew):
    """The Passengers object, opened at `indent`, for this crew."""
    inner = indent + "  "
    lines = [indent + '<object type="Passengers">']
    for archetype in crew:
        lines.append(inner + '<object type="Passenger">')
        lines.append(inner + '  <value name="archPassenger" type="String">%s</value>' % archetype)
        lines.append(inner + "</object>")
    lines.append(indent + "</object>")
    return lines


def main(paths):
    written = 0
    for path, (library, only) in zip(paths, LIBRARIES):
        with open(path, encoding="utf-8") as handle:
            lines = handle.read().splitlines()
        blocks = {name: lines[start:end] for name, start, end in prototypes(lines)}
        for name in CREW:
            if name not in blocks:
                sys.exit("%s: no archetype %s" % (path, name))
        for name, block in blocks.items():
            if not name.startswith(PATROLS) or (only is not None and name not in only):
                continue
            vehicle = re.search(r'name="archVehicle" type="String">([^<]*)<', "\n".join(block)).group(1)
            seats = sum(1 for l in blocks[vehicle] if l.lstrip().startswith("<seat "))
            if seats == 0:
                sys.exit("%s: %s has no seats" % (path, vehicle))
            first, last, indent = object_lines(block, "Passengers")
            block[first:last + 1] = passenger_lines(indent, crew_list(seats))
            out = fragment_path(LAYER, library, name)
            write(out, block)
            written += 1
            print("%s %s %d" % (os.path.relpath(out, LAYER), vehicle, seats))
    print("%d fragments" % written)


if __name__ == "__main__":
    main(sys.argv[1:4])
