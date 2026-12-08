# Writes src/posts_table.inc: every guard post of both worlds and the placed soldiers that garrison it. --check compares it with a community mod's lists.
import glob
import math
import re
import subprocess
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[2] / "scripts"))
from modstatus import MAIN_TREE  # noqa: E402

DERIVED = MAIN_TREE / "tmp" / "derived" / "guard-posts"
RANGE_CONTENT = HERE.parents[1] / "DevTools" / "range" / "content"
RANGE = RANGE_CONTENT / "mods"
GAMEFILES = MAIN_TREE / "tmp" / "gamefiles" / "worlds" / "worlds"
LEGACY = MAIN_TREE / "tmp" / "legacy" / "scubrahs-patch" / "layer" / "mods" / "_hash"
CLI = MAIN_TREE / "tools" / "JackAll" / "src" / "JackAll.Cli" / "bin" / "Release" / "net10.0" / "jackall-cli.exe"
OUT = HERE.parent / "src" / "posts_table.inc"

KINDS = ["Ammo", "Health", "Explosives", "Fuel"]
RADIUS = 60.0
# The Pala posts' layer, held off through the opening sequence and on in free roam.
PALA_LAYER = "missions\\_disableformission\\pgp_ai"


def decode(fmt, source, xml):
    xml.parent.mkdir(parents=True, exist_ok=True)
    result = subprocess.run([str(CLI), fmt, "decode", str(source), "-o", str(xml)], capture_output=True, text=True)
    if result.returncode != 0:
        sys.exit(f"jackall-cli {fmt} decode {source} failed:\n{result.stdout}{result.stderr}")


# The decoded world data of one world, decoded from the game files into DERIVED when it is not there yet.
def world_files(world):
    maps = DERIVED / f"world{world}.mapsdata.xml"
    if not maps.exists():
        decode("fcb", GAMEFILES / f"world{world}" / "generated" / f"world{world}.mapsdata.fcb", maps)
    sectors = DERIVED / f"w{world}-sectors"
    if not sectors.exists():
        pattern = str(GAMEFILES / "levels" / f"w{world}_*" / "generated" / "worldsectors" / "worldsector*.data.fcb")
        for fcb in map(Path, glob.glob(pattern)):
            if b"enemy_archetypes" in fcb.read_bytes():
                level = fcb.parent.parent.parent.name
                decode("fcb", fcb, sectors / f"{level}_{fcb.name[:-len('.fcb')]}.xml")
    return maps, sorted(sectors.glob("*.xml"))


def position(entity):
    v = entity.find("value[@name='hidPos']")
    return None if v is None else tuple(float(c.text) for c in v)


def entities(root):
    for layer in root.iter("object"):
        if layer.get("type") != "MissionLayer":
            continue
        path = layer.find("value[@name='text_PathId']")
        path = path.text.lower() if path is not None and path.text else ""
        for entity in layer.findall("object[@type='Entity']"):
            archetype = entity.find("value[@name='tplCreatureType']")
            if archetype is not None and position(entity):
                yield path, archetype.text, entity


# Marker id -> (x, y, kind) of every guard post among the (archetype, entity) pairs, in id order.
def read_posts(placed):
    posts = {}
    for archetype, entity in placed:
        if "Objectives.PGP.PGP_" in archetype:
            x, y, _ = position(entity)
            kind = KINDS.index(archetype.rsplit("PGP_", 1)[-1])
            posts[int(entity.find("value[@name='disEntityId']").text)] = (x, y, kind)
    return dict(sorted(posts.items()))


def read_world(world):
    maps, sector_files = world_files(world)
    posts = read_posts((archetype, entity) for _, archetype, entity in entities(ET.parse(maps).getroot()))
    soldiers = {}
    for file in sector_files:
        for layer, archetype, entity in entities(ET.parse(file).getroot()):
            if archetype.startswith("enemy_archetypes.") and "Corpse" not in archetype:
                soldiers[int(entity.find("value[@name='disEntityId']").text)] = (layer, archetype, position(entity))
    return posts, soldiers


# The test range's markers and placed soldiers, read from its hand-authored fragments in the shapes read_world returns.
def read_range():
    def fragments(folder):
        for file in sorted(folder.glob("**/*.xml")):
            entity = ET.parse(file).getroot()
            archetype = entity.find("value[@name='tplCreatureType']")
            if archetype is not None and position(entity):
                yield archetype.text, entity

    posts = read_posts(fragments(RANGE_CONTENT / "mapsdata"))
    soldiers = {}
    for archetype, entity in fragments(RANGE / "levels" / "testrange" / "generated" / "worldsectors"):
        if archetype.startswith("enemy_archetypes."):
            soldiers[int(entity.find("value[@name='disEntityId']").text)] = ("main", archetype, position(entity))
    return posts, soldiers


def distance(a, b):
    return math.hypot(a[0] - b[0], a[1] - b[1])


# Mission layer path -> (mission name, whether the layer is on at world start), from the world descriptor.
def read_layers(world):
    xml = DERIVED / f"world{world}.game.decoded.xml"
    if not xml.exists():
        decode("rml", GAMEFILES / f"world{world}" / "generated" / f"world{world}.game.xml", xml)
    layers = {}
    for mission in ET.parse(xml).getroot().iter("Mission"):
        for layer in mission.iter("Layer"):
            path = layer.get("PathId", "").lower()
            on = layer.get("MissionLayerActiveDflt") == "1"
            layers[path] = (mission.get("Name"), on or layers.get(path, (None, False))[1])
    return layers


# Soldier id -> (index of its post, distance to it) for every soldier within the radius of a post.
def near_posts(posts, soldiers):
    ids = list(posts)
    result = {}
    for soldier, (_, _, pos) in soldiers.items():
        d, nearest = min((distance(posts[p], pos), i) for i, p in enumerate(ids))
        if d <= RADIUS:
            result[soldier] = (nearest, d)
    return result


# The near soldiers that garrison: on main, the Pala layer or a layer that is on at world start, and not a mission's own archetype.
def garrisons(near, soldiers, layers):
    return {s: v for s, v in near.items()
            if (soldiers[s][0] in ("main", PALA_LAYER) or layers.get(soldiers[s][0], (None, False))[1])
            and not soldiers[s][1].startswith("enemy_archetypes.Missions.")}


def write_table(tables):
    lines = ["// Generated by data/posts.py from the game's world data and the test range's fragments. Do not edit.", ""]
    for name, (posts, guards) in tables.items():
        lines.append(f"inline constexpr Post k{name}Posts[] = {{")
        for marker, (x, y, kind) in posts.items():
            lines.append(f"    {{{marker}ull, {x:.2f}f, {y:.2f}f, {kind}}},")
        lines += ["};", "", f"inline constexpr Guard k{name}Guards[] = {{"]
        for soldier in sorted(guards):
            lines.append(f"    {{{soldier}ull, {guards[soldier][0]}}},")
        lines += ["};", ""]
    OUT.write_text("\n".join(lines), encoding="utf-8")


# The outpost scripts of the community mod as sets of guard ids, per world.
def legacy_lists():
    lists = {1: [], 2: []}
    for file in glob.glob(str(LEGACY / "*.lua")):
        text = Path(file).read_text(encoding="utf8", errors="replace")
        mission = re.search(r'\.Mission = "Missions/Outposts/w(\d)_', text)
        if "Functional Outposts" in text and mission:
            lists[int(mission.group(1))].append(set(map(int, re.findall(r'\.Pawn = "(\d+)"', text))))
    return lists


def check(worlds, soldiers_by_world):
    legacy = legacy_lists()
    for world, (posts, guards) in worlds.items():
        theirs = set().union(*legacy[world])
        ours = set(guards)
        hit = ours & theirs
        print(f"world {world}: {len(legacy[world])} outposts, {len(theirs)} legacy guards, {len(ours)} ours, "
              f"precision {len(hit) / len(ours):.3f}, recall {len(hit) / len(theirs):.3f}")
        for soldier in sorted(ours ^ theirs):
            entry = soldiers_by_world[world].get(soldier)
            side = "only ours" if soldier in ours else "only legacy"
            if entry is None:
                print(f"  {soldier} {side}: not a placed soldier")
                continue
            layer, _, pos = entry
            d = min(distance(p, pos) for p in posts.values())
            print(f"  {soldier} {side}: {d:.1f} m, layer {layer}")


def main():
    worlds, soldiers_by_world = {}, {}
    for world in (1, 2):
        posts, soldiers = read_world(world)
        layers = read_layers(world)
        worlds[world] = (posts, garrisons(near_posts(posts, soldiers), soldiers, layers))
        soldiers_by_world[world] = soldiers
    if "--check" in sys.argv[1:]:
        check(worlds, soldiers_by_world)
        return
    range_posts, range_soldiers = read_range()
    tables = {f"World{world}": table for world, table in worlds.items()}
    tables["TestRange"] = (range_posts, garrisons(near_posts(range_posts, range_soldiers), range_soldiers, {}))
    write_table(tables)


main()
