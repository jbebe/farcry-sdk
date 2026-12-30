"""Write the layer's foot-patrol point archetypes: one STP_archetypes.Duty.Patrol copy per route a land
road patrol drives, with that route's path entity baked into its Patrol action, and the plugin's table of every
patrol and its route.

Each fragment is a Duty.Patrol archetype copied whole out of a decoded entity library under a new name and
id, its entPathName set to the path's entity id. A route is a land ghost's `entPathToFollow` in the world's
mapsdata; a boat's is written as path 0, and convoys and mission patrols are left out. The test range's routes are the paths its
patrol points name, as ghost 0, and those of the ghosts its mapsdata fragments place. The plugin spawns a
point from the archetype by name, so each path needs its own.

    jackall-cli fcb decode <world1 entitylibrary.fcb> -o world1.xml
    jackall-cli fcb decode <world2 entitylibrary.fcb> -o world2.xml
    jackall-cli fcb decode <tmpla entitylibrary.fcb> -o tmpla.xml
    jackall-cli fcb decode <world1.mapsdata.fcb> -o world1.mapsdata.xml
    jackall-cli fcb decode <world2.mapsdata.fcb> -o world2.mapsdata.xml
    python data\\footpaths.py world1.xml world2.xml tmpla.xml world1.mapsdata.xml world2.mapsdata.xml

tmpla's library is the one DevTools' test range copies, so its fragments are written for worlds\\testrange.
"""
import glob
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "..", "scripts"))
from entity_fragments import find_value, fragment_path, prototypes, replace_value, write

LAYER = os.path.join(HERE, "..", "layer", "mods")
TABLE = os.path.join(HERE, "..", "src", "footpaths_table.inc")
RANGE = os.path.join(HERE, "..", "..", "DevTools", "range", "content", "mods", "levels", "testrange",
                     "generated", "worldsectors")
RANGE_MAPSDATA = os.path.join(HERE, "..", "..", "DevTools", "range", "content", "mapsdata")

STOCK = "STP_archetypes.Duty.Patrol"
PREFIX = "STP_archetypes.OutpostOverhaul.Patrol_"
FIRST_ID = 82101
PATROLS = "GhostPatrols.Patrols."
LAND = "vehicle.Land."
# World, its library's place in the layer, and the C++ array its table is written as.
WORLDS = (
    ("world1", ("worlds", "world1", "generated", "entitylibrary.fcb"), "kWorld1FootPaths"),
    ("world2", ("worlds", "world2", "generated", "entitylibrary.fcb"), "kWorld2FootPaths"),
    ("testrange", ("worlds", "testrange", "generated", "entitylibrary.fcb"), "kTestRangeFootPaths"),
)


def read_lines(path):
    with open(path, encoding="utf-8-sig") as handle:
        return handle.read().splitlines()


def patrol_ghosts(library, mapsdata):
    """Every patrol ghost of the world as (ghost id, path id), a boat's path 0, sorted by ghost id."""
    blocks = {name: "\n".join(library[start:end]) for name, start, end in prototypes(library)}
    land = {name for name, text in blocks.items() if name.startswith(PATROLS)
            and find_value(text, "archVehicle", "String").startswith(LAND)}
    text = "\n".join(mapsdata)
    ghosts = []
    for entity in re.finditer(r'<value name="tplCreatureType" type="String">(GhostPatrols\.Patrols\.[^<]*)</value>'
                              r'(.*?)<object type="Ghost">\s*<value name="entPathToFollow" type="Int64">(-?\d+)</value>',
                              text, re.S):
        # The lazy span must not have crossed into another entity.
        assert "disEntityId" in entity.group(2) and entity.group(2).count('name="tplCreatureType"') == 0, entity.group(1)
        ghosts.append((int(re.search(r'name="disEntityId" type="Int64">(\d+)<', entity.group(2)).group(1)),
                       int(entity.group(3)) if entity.group(1) in land else 0))
    return sorted(ghosts)


def range_ghosts(library):
    """The patrol ghosts the test range's mapsdata fragments place, as patrol_ghosts gives them."""
    lines = []
    for fragment in sorted(glob.glob(os.path.join(RANGE_MAPSDATA, "*.xml"))):
        lines += read_lines(fragment)
    return patrol_ghosts(library, lines)


def range_paths():
    """The path ids the test range's patrol points name, sorted."""
    paths = set()
    for point in glob.glob(os.path.join(RANGE, "*", "testrange_*patrol.*.xml")):
        with open(point, encoding="utf-8") as handle:
            paths.add(int(re.search(r'name="entPathName" type="Int64">(\d+)<', handle.read()).group(1)))
    return sorted(paths)


def point_block(block, path, entity_id):
    """The stock archetype's lines under its new name and id, its Patrol action naming the path."""
    text = "\n".join(block)
    name = PREFIX.split(".", 1)[1] + str(path)
    for kind, old, new in (("Name", "Duty.Patrol", name), ("hidName", STOCK, PREFIX + str(path))):
        text = replace_value(text, kind, "String", old, new)
    text = replace_value(text, "disEntityId", "Int64", find_value(text, "disEntityId", "Int64"), str(entity_id))
    text = replace_value(text, "entPathName", "Int64", "-1", str(path))
    return text.split("\n")


def table(rows):
    """The C++ table of each world's (ghost, path) pairs."""
    out = ["// Generated by data/footpaths.py; the includer declares struct FootPath { uint64_t ghost; uint64_t path; };"]
    for world, _, array in WORLDS:
        out.append("static const FootPath %s[] = {" % array)
        out += ["    {%dULL, %dULL}," % pair for pair in rows[world]]
        out.append("};")
    return "\n".join(out) + "\n"


def main(libraries, mapsdata):
    entity_id = FIRST_ID
    rows = {}
    for (world, library, _), path in zip(WORLDS, libraries):
        lines = read_lines(path)
        stock = {name: lines[start:end] for name, start, end in prototypes(lines)}
        if world == "testrange":
            rows[world] = sorted([(0, p) for p in range_paths()] + range_ghosts(lines))
        else:
            rows[world] = patrol_ghosts(lines, read_lines(mapsdata[len(rows)]))
        paths = sorted({p for _, p in rows[world] if p != 0})
        assert all(p > 0 for p in paths), world
        for p in paths:
            write(fragment_path(LAYER, library, PREFIX + str(p)), point_block(stock[STOCK], p, entity_id))
            entity_id += 1
        print("%s: %d ghosts, %d paths" % (world, len(rows[world]), len(paths)))
    write(TABLE, table(rows))
    print("ids %d..%d" % (FIRST_ID, entity_id - 1))


if __name__ == "__main__":
    main(sys.argv[1:4], sys.argv[4:6])
