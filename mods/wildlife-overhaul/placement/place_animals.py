"""Places Wildlife Overhaul's new animals in worlds 1 and 2 as world sector fragments: place_animals.py.

Hyenas go in packs of three, a little way out from a retail herd of grazers, at most PACKS per world and
no two packs closer than SPACING. A pack stands on navmesh the grazer it steps out from can walk to, on
even ground clear of every rock, tree and building. Each instance copies the nearest
grazer's, its baked lighting included, stands on the terrain the sector's .sdat gives and joins its
sector's main layer. Fish shoals go where the water is deep enough over their whole zone and a bank
is near, at most SHOALS per world and no two closer than SHOAL_SPACING, in the middle of the water
column. Retail sectors are read from the main tree's tmp/gamefiles; the ones decoded are kept in
tmp/derived/placement-sectors.
"""
import math
import re
import shutil
import struct
import subprocess
import sys
import zlib
from functools import cache
from pathlib import Path

HERE = Path(__file__).resolve().parent
MOD = HERE.parent
REPO = MOD.parents[1]
LEVELS_OUT = MOD / "layer" / "mods" / "levels"
CLI = REPO / "tools/JackAll/src/JackAll.Cli/bin/Release/net10.0/jackall-cli.exe"
MAIN = Path(subprocess.run(["git", "-C", str(REPO), "rev-parse", "--path-format=absolute", "--git-common-dir"],
                           capture_output=True, text=True, check=True).stdout.strip()).parent
LEVELS = MAIN / "tmp/gamefiles/worlds/worlds/levels"
DERIVED = MAIN / "tmp/derived/placement-sectors"

GRAZERS = ("Zebra", "Wildebeest", "Gazelle", "CapeBuffalo")
HERD_LINK = 80.0
PACKS, SPACING = 6, 400.0
# Ostriches and lions go in threes beside herds as hyenas do, SPACING apart, on herds OSTRICH_APART from any
# hyena pack's or ostrich group's; lions are rare.
OSTRICH_FLOCKS, OSTRICH_APART, PRIDES = 6, 200.0, 3
PACK = [(0.0, 0.0), (3.2, 1.5), (-1.8, 3.4)]
# How far out from a grazer, away from its herd's centre, a pack may stand, and how near any grazer: a
# panicking animal alarms every other within its panic stim's 20 m, and a predator should not flee with prey.
STEPS = (35.0, 45.0, 55.0)
PANIC_REACH = 30.0
# Steepest rise across a pack's footprint, and the least distance to a static object's origin, in metres.
MAX_RISE, CLEARANCE = 2.0, 10.0
# The mod's own entity ids; no retail id comes near.
FIRST_ID = 2099000001000000000

SHOALS, SHOAL_SPACING = 24, 120.0
# A shoal's zone radius (the archetype's) plus a margin, the least water over all of it, the most a
# zone grows to in deep water, and how far off a bank may be.
SHOAL_REACH, MIN_DEPTH, MAX_ZONE, BANK = 7.0, 2.5, 3.0, 20.0
CROCODILES, CROC_SPACING = 10, 300.0
# The highest a bank a crocodile lies on stands above the water, the steepest rise across it, how deep the water
# within CROC_REACH must be, and where that water is looked for.
BANK_HEIGHT, CROC_RISE, DEEP_WATER, CROC_REACH = 0.8, 0.6, 1.0, 4.0
SNAKES, SNAKE_SPACING = 12, 300.0
# How far from a rock's origin a snake lies; how far off every static object a lone animal keeps, and the most
# the ground under it may rise (a snake's 4 m length).
ROCK_GAP, CLEAR, LEVEL = 2.5, 2.0, 0.8
ROCK = re.compile(r'"String">graphics\\terrain\\rocks\\')
LEOPARDS, LEOPARD_SPACING, LEOPARD_GAP = 4, 600.0, 3.0
# A rock outcrop, where leopards and baboons lie up: OUTCROP rocks within OUTCROP_REACH, REMOTE from any settlement,
# its ground rising no more than OUTCROP_RISE under an animal.
OUTCROP, OUTCROP_REACH, REMOTE, OUTCROP_RISE = 3, 15.0, 150.0, 1.0
# Bushpigs root in threes on dry ground by water, with water deeper than DRY within SOUNDER_WATER.
SOUNDERS, SOUNDER_SPACING, DRY = 5, 500.0, 0.3
# Village dogs roam each world's town, Pala and Mosate Selao (docs/docs/lore/set-dressing/reading-the-world.md).
TOWNS = {"w1": (2590, 2483), "w2": (2592, 2520)}
DOGS, DOG_SPACING, TOWN_REACH = 4, 30.0, 120
# Baboons sit in troops of TROOP round one rock of an outcrop, TROOP_GAP from it, as leopards lie up.
TROOPS, TROOP, TROOP_SPACING, TROOP_GAP = 3, 6, 800.0, 4.0
# Tortoises walk alone in the open; crabs sit in threes at the water's edge, water within CRAB_WATER.
TORTOISES, TORTOISE_SPACING = 10, 400.0
CRAB_GROUPS, CRAB_SPACING, CRAB_GROUP = 8, 400.0, [(0.0, 0.0), (1.2, 0.6), (-0.8, 1.1)]
# Bird flocks: (flocks per world, spacing, height above the ground, the archetype's zone height).
CROWS, EAGLES, VULTURE_SKIES = (6, 600.0, 15.0, 6.0), (3, 1200.0, 45.0, 10.0), (2, 1200.0, 40.0, 8.0)
# A picked-over kill: its props (archetype, offset), vultures 2.5 m round it facing in, and a flock 35 m above.
CARCASSES, CARCASS_SPACING, CARCASS_VULTURES = 4, 1000.0, 3
CARCASS = [("OA_DetailObjects.DetailObjects.BonesRibcageWildebeest", 0.0, 0.0),
           ("OA_DetailObjects.DetailObjects.CutMeat03_BK", 0.9, 0.4),
           ("OA_DetailObjects.DetailObjects.CutMeat03_BK", -0.7, -0.6)]
STATIC = re.compile("CStaticPhysComponent")
# What marks a settlement, buildings, roads, fences and the points people stand at, and how far off a snake keeps.
SETTLED = re.compile(r'"String">graphics\\(buildings|infrastructures)\\|"String">STP_archetypes\.(Duty|Rest|Social|Layered)')
WILD = 40.0
# A placed animal with the baked lighting of an open spot, as the hyenas' grazers carry it.
LONE = """<object type="Entity">
  <value name="tplCreatureType" type="String">{archetype}</value>
  <value name="hidName" type="String">{name}</value>
  <value name="disEntityId" type="Int64">{entity_id}</value>
  <value name="hidPos" type="Vector3">
    <x>{x:.2f}</x>
    <y>{y:.2f}</y>
    <z>{z:.4f}</z>
  </value>
  <value name="hidPos_precise" type="Vector3">
    <x>{x:.2f}</x>
    <y>{y:.2f}</y>
    <z>{z:.4f}</z>
  </value>
  <value name="hidAngles" type="Vector3">
    <x>0</x>
    <y>0</y>
    <z>{yaw}</z>
  </value>
  <object type="Components">
    <object type="CGraphicComponent">
      <value name="olgLightGroup" type="Hash">00000081</value>
      <value name="hidSkyOcclusion0" type="Hash">F2FFFFFF</value>
      <value name="hidSkyOcclusion1" type="Hash">F2FFFFFF</value>
      <value name="hidSkyOcclusion2" type="Hash">F2FFFFFF</value>
      <value name="hidSkyOcclusion3" type="Hash">F2FFFFFF</value>
      <value name="hidGroundColor" type="Hash">FE423428</value>
      <value name="hidObjectHeight" type="Float">0.3</value>
      <value name="hidHeightAbove" type="Float">{z:.4f}</value>
      <value name="hidHasAmbientValues" type="Bool">True</value>
    </object>
    <object type="CEventComponent">
      <value name="hidHasAliasName" type="Bool">False</value>
      <object type="hidLinks" />
    </object>
  </object>
</object>
"""
# A placed flock, a shoal or birds, with its zone's height.
FLOCK = """<object type="Entity">
  <value name="tplCreatureType" type="String">{archetype}</value>
  <value name="hidName" type="String">{name}</value>
  <value name="disEntityId" type="Int64">{entity_id}</value>
  <value name="hidPos" type="Vector3">
    <x>{x:.2f}</x>
    <y>{y:.2f}</y>
    <z>{z:.4f}</z>
  </value>
  <value name="hidPos_precise" type="Vector3">
    <x>{x:.2f}</x>
    <y>{y:.2f}</y>
    <z>{z:.4f}</z>
  </value>
  <object type="Components">
    <object type="CBoidsComponent">
      <value name="fZoneHeight" type="Float">{zone:.2f}</value>
    </object>
    <object type="CEventComponent">
      <value name="hidHasAliasName" type="Bool">False</value>
      <object type="hidLinks" />
    </object>
  </object>
</object>
"""
SECTOR, GRID, SCALE, BLOB = 64, 65, 1 / 128, 0x250
ENTITY = re.compile(r'\n    <object type="Entity">\n.*?\n    </object>', re.S)
POSITION = re.compile(r'"hidPos" type="Vector3">\s*<x>([^<]+)</x>\s*<y>([^<]+)</y>\s*<z>([^<]+)</z>')


def cli(*args):
    run = subprocess.run([str(CLI), *map(str, args)], capture_output=True, text=True)
    if run.returncode != 0:
        sys.exit(f"jackall-cli {' '.join(map(str, args[:2]))} failed:\n{run.stdout}{run.stderr}")


def levels_by_sector():
    """{(world, sector): level folder} for every world sector of worlds 1 and 2."""
    return {(fcb.parents[2].name[:2], int(re.search(r"(\d+)", fcb.name).group(1))): fcb.parents[2].name
            for fcb in LEVELS.glob("w[12]_*/generated/worldsectors/worldsector*.data.fcb")}


@cache
def decoded(level, sector):
    """A retail world sector as XML, decoded once into tmp/derived."""
    xml = DERIVED / level / f"worldsector{sector}.data.xml"
    if not xml.exists():
        xml.parent.mkdir(parents=True, exist_ok=True)
        cli("fcb", "decode", LEVELS / level / "generated" / "worldsectors" / f"worldsector{sector}.data.fcb", "-o", xml)
        (DERIVED / "SOURCE.txt").write_text(
            "Retail world sectors near Wildlife Overhaul's placements, each tmp/gamefiles/worlds/worlds/levels/<level>/\n"
            "generated/worldsectors/worldsector<N>.data.fcb decoded with jackall-cli fcb decode <f> -o <level>/\n"
            "worldsector<N>.data.xml by mods/wildlife-overhaul/placement/place_animals.py.\n", encoding="utf-8")
    return xml.read_text(encoding="utf-8-sig")


def main_layer_grazers(text):
    """(archetype, position, entity xml) of each grazer placed in a sector's main layer."""
    main = re.search(r'<object type="MissionLayer">\s*<value name="text_PathId" type="String">main</value>(.*?)\n  </object>',
                     text, re.S)
    found = []
    for entity in ENTITY.finditer(main.group(1) if main else ""):
        body = entity.group(0)
        kind = re.search(r'"tplCreatureType" type="String">Animals\.Quadrupeds\.(\w+)<', body)
        if kind and kind.group(1) in GRAZERS:
            found.append((kind.group(1), tuple(float(v) for v in POSITION.search(body).groups()), body))
    return found


def neighbours(levels_of, world, sector):
    """(level, sector) of a sector and of each of the eight around it that exists."""
    return [(level, s) for dy in (-80, 0, 80) for dx in (-1, 0, 1)
            if (level := levels_of.get((world, s := sector + dy + dx)))]


@cache
def placed(level, sector, kind):
    """Where each entity placed in a sector whose text matches `kind` stands, in x and y."""
    return [(float(pos.group(1)), float(pos.group(2))) for entity in ENTITY.finditer(decoded(level, sector))
            if kind.search(entity.group(0)) and (pos := POSITION.search(entity.group(0)))]


def statics(levels_of, world, sector):
    """Where each static object, a rock, tree or building, stands in a sector and the eight around it."""
    return [p for level, s in neighbours(levels_of, world, sector) for p in placed(level, s, STATIC)]


def settled(levels_of, world, x, y, reach=WILD):
    """Whether a point is within `reach` of a settlement, looked for in its sector and the eight around it."""
    return any(math.dist((x, y), p) < reach for level, s in neighbours(levels_of, world, sector_of(x, y))
               for p in placed(level, s, SETTLED))


def spread(points, key, spacing, count, site_of):
    """Up to `count` sites, `spacing` apart, from points tried in the order `key` scrambles them into, so that
    they spread over the world: site_of(x, y) for each point it accepts."""
    sites = []
    for point in sorted(points, key=key):
        if all(math.dist(point, s[:2]) >= spacing for s in sites) and (site := site_of(*point)):
            sites.append(site)
            if len(sites) == count:
                break
    return sites


def water_points(levels_of, world, step):
    """Every `step` m point of a world's water sectors."""
    return [(x, y) for (w, sector) in levels_of if w == world
            for x0, y0 in [((sector % 80) * SECTOR, (sector // 80) * SECTOR)]
            if water(levels_of, world, x0, y0) is not None
            for y in range(y0 + step // 2, y0 + SECTOR, step) for x in range(x0 + step // 2, x0 + SECTOR, step)]


def herds(animals):
    """Animals within HERD_LINK of each other, as (centroid, members), the biggest first."""
    groups = []
    for animal in animals:
        joined = [g for g in groups if any(math.dist(animal[1][:2], m[1][:2]) < HERD_LINK for m in g)]
        merged = [animal] + [m for g in joined for m in g]
        groups = [g for g in groups if g not in joined] + [merged]
    out = [((sum(m[1][0] for m in g) / len(g), sum(m[1][1] for m in g) / len(g)), g) for g in groups]
    return sorted(out, key=lambda h: (-len(h[1]), h[0]))


def sector_of(x, y):
    return int(y // SECTOR) * 80 + int(x // SECTOR)


def sector_data(levels_of, world, x, y):
    """The .sdat of the sector a point is in, or None where there is no sector or it has no .sdat."""
    level = levels_of.get((world, sector_of(x, y)))
    return sdat(level, sector_of(x, y)) if level else None


def ground(levels_of, world, x, y):
    """The terrain height at a point, from its sector's .sdat, or None where it is a hole or no sector."""
    data = sector_data(levels_of, world, x, y)
    if data is None:
        return None
    fx, fy = x % SECTOR, y % SECTOR
    col, row = int(fx), int(fy)
    tx, ty = fx - col, fy - row

    def cell(r, c):
        at = BLOB + (r * GRID + c) * 4
        if data[at + 3] >> 5 == 7:
            return None
        return struct.unpack_from("<H", data, at)[0] * SCALE

    corners = [cell(row, col), cell(row, col + 1), cell(row + 1, col), cell(row + 1, col + 1)]
    if None in corners:
        return None
    top = corners[0] + (corners[1] - corners[0]) * tx
    bottom = corners[2] + (corners[3] - corners[2]) * tx
    return top + (bottom - top) * ty


@cache
def sdat(level, sector):
    """A sector's terrain and water header, or None for the few sectors that have none."""
    path = LEVELS / level / "generated" / "sdat" / f"sd{sector}.sdat"
    return path.read_bytes() if path.exists() else None


def water(levels_of, world, x, y):
    """The water level over a point, from its sector's .sdat, or None where the sector has no water."""
    data = sector_data(levels_of, world, x, y)
    has_water, level = struct.unpack_from("<I4xf", data, 0x34) if data else (0, None)
    return level if has_water else None


def ring(radii, step):
    """Offsets of points on circles of the given radii, every `step` degrees."""
    return [(r * math.cos(math.radians(a)), r * math.sin(math.radians(a))) for r in radii for a in range(0, 360, step)]


# Where a shoal's water is sounded, its centre and two rings out to SHOAL_REACH, and where a bank is looked for.
ZONE_POINTS = [(0.0, 0.0)] + ring((SHOAL_REACH / 2, SHOAL_REACH), 30)
BANK_POINTS = ring((BANK / 2, BANK), 20)
CROC_WATER = ring((CROC_REACH / 2, CROC_REACH), 30)
SOUNDER_WATER = ring((12.0, 24.0), 30)
CRAB_WATER = ring((1.5, 3.0), 30)
# A point and four 2 m round it, where a lone animal's ground is sounded.
CROSS = [(0.0, 0.0)] + ring((2.0,), 90)


def shoal_site(levels_of, world, x, y):
    """(z, zone height) of a shoal centred at a point whose zone has MIN_DEPTH of one water over all of
    it and a bank within BANK, or None."""
    surface = water(levels_of, world, x, y)
    if surface is None:
        return None
    beds = []
    for dx, dy in ZONE_POINTS:
        bed = ground(levels_of, world, x + dx, y + dy)
        if bed is None or surface - bed < MIN_DEPTH or water(levels_of, world, x + dx, y + dy) != surface:
            return None
        beds.append(bed)
    banks = (ground(levels_of, world, x + dx, y + dy) for dx, dy in BANK_POINTS)
    if not any(bank is not None and bank > surface for bank in banks):
        return None
    top = max(beds)
    return (surface + top) / 2, min(surface - top - 1.0, MAX_ZONE)


def shoal_sites(levels_of, world):
    """Up to SHOALS shoal positions over a world's water, each (x, y, z, zone height), SHOAL_SPACING apart."""
    return spread(water_points(levels_of, world, 8), lambda p: zlib.crc32(f"{p[0]},{p[1]}".encode()), SHOAL_SPACING,
                  SHOALS, lambda x, y: (x, y, *site) if (site := shoal_site(levels_of, world, x, y)) else None)


def rock_spots(levels_of, world, sector, gap, rise, wild=WILD, outcrop=1, members=1):
    """`members` (x, y, z, yaw) `gap` from one rock of `outcrop` within OUTCROP_REACH, `wild` from settlements, on
    dry walkable ground rising no more than `rise`, CLEAR of static objects; or None."""
    nearby = statics(levels_of, world, sector)
    rocks = placed(levels_of[(world, sector)], sector, ROCK)
    for rx, ry in rocks:
        if (sum(math.dist((rx, ry), r) < OUTCROP_REACH for r in rocks) < outcrop
                or settled(levels_of, world, rx, ry, wild)):
            continue
        spots = []
        for angle in range(0, 360, 45):
            x, y = rx + gap * math.cos(math.radians(angle)), ry + gap * math.sin(math.radians(angle))
            heights = [ground(levels_of, world, x + dx, y + dy) for dx, dy in CROSS]
            surface = water(levels_of, world, x, y)
            if (None in heights or max(heights) - min(heights) > rise or walkable(levels_of, world, x, y) is None
                    or (surface is not None and min(heights) < surface)
                    or any(math.dist((x, y), s) < CLEAR for s in nearby)):
                continue
            spots.append((x, y, heights[0], (angle + 90) % 360))
            if len(spots) == members:
                return spots
    return None


def crocodile_site(levels_of, world, x, y):
    """(z, yaw facing the water) of a crocodile on a bank: dry walkable ground at most BANK_HEIGHT above the
    water, level within CROC_RISE, with water DEEP_WATER deep within CROC_REACH; or None."""
    surface = water(levels_of, world, x, y)
    z = ground(levels_of, world, x, y)
    if surface is None or z is None or not surface <= z <= surface + BANK_HEIGHT:
        return None
    heights = [z] + [ground(levels_of, world, x + dx, y + dy) for dx, dy in ring((1.5,), 90)]
    if None in heights or max(heights) - min(heights) > CROC_RISE or walkable(levels_of, world, x, y) is None:
        return None
    deep = [(dx, dy) for dx, dy in CROC_WATER
            if (bed := ground(levels_of, world, x + dx, y + dy)) is not None and surface - bed >= DEEP_WATER]
    if not deep:
        return None
    dx, dy = deep[0]
    return z, round(math.degrees(math.atan2(-dx, dy))) % 360


def crocodile_sites(levels_of, world):
    """Up to CROCODILES crocodile positions on a world's banks, each (x, y, z, yaw), CROC_SPACING apart and WILD
    from settlements."""
    def site_of(x, y):
        site = crocodile_site(levels_of, world, x, y)
        return (x, y, *site) if site and not settled(levels_of, world, x, y) else None

    return spread(water_points(levels_of, world, 4), lambda p: zlib.crc32(f"croc{p[0]},{p[1]}".encode()),
                  CROC_SPACING, CROCODILES, site_of)


def waterside_site(levels_of, world, x, y, layout, water_ring):
    """(x, y, a position per `layout` offset) of a group on dry ground by water deeper than DRY at a `water_ring`
    offset, or None."""
    surface = water(levels_of, world, x, y)
    if surface is None or settled(levels_of, world, x, y):
        return None
    spots = [(x + dx, y + dy) for dx, dy in layout]
    heights = [ground(levels_of, world, sx, sy) for sx, sy in spots]
    if None in heights or min(heights) < surface + DRY or max(heights) - min(heights) > MAX_RISE:
        return None
    reach = walkable(levels_of, world, x, y)
    if reach is None or any(walkable(levels_of, world, sx, sy) != reach for sx, sy in spots[1:]):
        return None
    if not any((bed := ground(levels_of, world, x + dx, y + dy)) is not None and bed < surface - DRY
               for dx, dy in water_ring):
        return None
    nearby = statics(levels_of, world, sector_of(x, y))
    if any(math.dist(spot, s) < CLEAR for spot in spots for s in nearby):
        return None
    return x, y, [(sx, sy, z) for (sx, sy), z in zip(spots, heights)]


def waterside_sites(levels_of, world, kind, count, spacing, step, layout, water_ring):
    """Up to `count` groups over a world's waterside, `spacing` apart, tried every `step` m in an order `kind`
    scrambles."""
    return spread(water_points(levels_of, world, step), lambda p: zlib.crc32(f"{kind}{p[0]},{p[1]}".encode()),
                  spacing, count, lambda x, y: waterside_site(levels_of, world, x, y, layout, water_ring))


def sky_sites(levels_of, world, points, key, count, spacing, height):
    """Up to `count` (x, y, z) `height` m above the ground at `points`, tried in `key` order, `spacing` apart."""
    def site_of(x, y):
        z = ground(levels_of, world, x, y)
        return None if z is None else (x, y, z + height)

    return spread(points, key, spacing, count, site_of)


def sector_centres(levels_of, world):
    return [((s % 80 + 0.5) * SECTOR, (s // 80 + 0.5) * SECTOR) for w, s in levels_of if w == world]


def sector_sites(levels_of, world, kind, count, spacing, site_of):
    """Up to `count` of site_of(a sector's centre), `spacing` apart, sectors tried in an order `kind` scrambles."""
    return spread(sector_centres(levels_of, world), lambda p: zlib.crc32(f"{kind}{sector_of(*p)}".encode()), spacing,
                  count, site_of)


def open_ground(levels_of, world, x, y):
    """The height of dry walkable ground at a point CLEAR of every static object, or None."""
    z = ground(levels_of, world, x, y)
    surface = water(levels_of, world, x, y)
    if (z is None or (surface is not None and z < surface + DRY) or walkable(levels_of, world, x, y) is None
            or any(math.dist((x, y), s) < CLEAR for s in statics(levels_of, world, sector_of(x, y)))):
        return None
    return z


def open_sites(levels_of, world, kind, count, spacing):
    """Up to `count` (x, y, z, yaw) alone on open ground, level within LEVEL and WILD from any settlement."""
    def site_of(x, y):
        z = open_ground(levels_of, world, x, y)
        heights = [ground(levels_of, world, x + dx, y + dy) for dx, dy in CROSS]
        if z is None or None in heights or max(heights) - min(heights) > LEVEL or settled(levels_of, world, x, y):
            return None
        return x, y, z, zlib.crc32(f"{kind}{x},{y}".encode()) % 360

    return sector_sites(levels_of, world, kind, count, spacing, site_of)


def dog_sites(levels_of, world):
    """Up to DOGS (x, y, z, yaw) on open ground in a world's town, within TOWN_REACH of its point, DOG_SPACING apart."""
    tx, ty = TOWNS[world]

    def site_of(x, y):
        z = open_ground(levels_of, world, x, y)
        if z is None or not settled(levels_of, world, x, y):
            return None
        return x, y, z, zlib.crc32(f"dog{x},{y}".encode()) % 360

    points = [(tx + dx, ty + dy) for dy in range(-TOWN_REACH, TOWN_REACH + 1, 6)
              for dx in range(-TOWN_REACH, TOWN_REACH + 1, 6) if math.hypot(dx, dy) <= TOWN_REACH]
    return spread(points, lambda p: zlib.crc32(f"dog{p[0]},{p[1]}".encode()), DOG_SPACING, DOGS, site_of)


def rock_sites(levels_of, world, kind, count, spacing, **site):
    """Up to `count` (x, y, spots) by rocks, `spacing` apart; `site` as rock_spots takes it."""
    return sector_sites(levels_of, world, kind, count, spacing,
                        lambda x, y: (s[0][0], s[0][1], s) if (s := rock_spots(levels_of, world, sector_of(x, y), **site))
                        else None)


@cache
def navmesh(level, sector):
    """(graph id, corners in x and y) of each dry triangle of a sector's navmesh; docs/docs/file-formats/nvm.md."""
    path = LEVELS / level / "generated" / "nv" / "sectors" / f"nv_{sector}.nvm"
    if not path.exists():
        return []
    b = path.read_bytes()
    min_x, min_y, max_x, max_y = struct.unpack_from("<4f", b, 0x14)
    scale = 1 << (15 - int(math.log2(2 * round(max(max_x - min_x, max_y - min_y)))))
    at = 0x32
    at += 4 + 4 * struct.unpack_from("<I", b, at)[0]
    count = struct.unpack_from("<I", b, at)[0]
    nodes = [(struct.unpack_from("<H", b, at + 4 + 48 * i + 0x08)[0], b[at + 4 + 48 * i + 0x18],
              struct.unpack_from("<3I", b, at + 4 + 48 * i + 0x1A)) for i in range(count)]
    at += 4 + 48 * count
    vertices = [struct.unpack_from("<2h", b, at + 4 + 6 * i) for i in range(struct.unpack_from("<I", b, at)[0])]
    centre = ((min_x + max_x) / 2, (min_y + max_y) / 2)
    xy = [(centre[0] + vx / scale, centre[1] + vy / scale) for vx, vy in vertices]
    return [(graph, tuple(xy[k] for k in corners)) for graph, water, corners in nodes if not water]


def walkable(levels_of, world, x, y):
    """(level, graph id) of the dry navmesh triangle under a point, or None."""
    sector = sector_of(x, y)
    level = levels_of.get((world, sector))
    for graph, (a, b, c) in navmesh(level, sector) if level else []:
        d1 = (x - b[0]) * (a[1] - b[1]) - (a[0] - b[0]) * (y - b[1])
        d2 = (x - c[0]) * (b[1] - c[1]) - (b[0] - c[0]) * (y - c[1])
        d3 = (x - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (y - a[1])
        if not ((d1 < 0 or d2 < 0 or d3 < 0) and (d1 > 0 or d2 > 0 or d3 > 0)):
            return level, graph
    return None


def pack_site(levels_of, world, centroid, members):
    """A pack's three positions, stepped out from a grazer away from its herd's centre onto navmesh the grazer
    can walk to, out of the herd's panic and on even ground clear of static objects; None when no grazer has room."""
    for step in STEPS:
        for grazer in members:
            gx, gy = grazer[1][:2]
            reach = walkable(levels_of, world, gx, gy)
            if reach is None:
                continue
            away = math.atan2(gy - centroid[1], gx - centroid[0]) if math.dist((gx, gy), centroid) > 1 else 0.0
            cx, cy = gx + step * math.cos(away), gy + step * math.sin(away)
            spots = [(cx + dx, cy + dy) for dx, dy in PACK]
            if any(math.dist(spot, m[1][:2]) < PANIC_REACH for spot in spots for m in members):
                continue
            if any(walkable(levels_of, world, x, y) != reach for x, y in spots):
                continue
            heights = [ground(levels_of, world, x, y) for x, y in spots]
            if None in heights or max(heights) - min(heights) > MAX_RISE:
                continue
            nearby = statics(levels_of, world, sector_of(cx, cy))
            if all(math.dist(spot, s) >= CLEARANCE for spot in spots for s in nearby):
                return [(x, y, z) for (x, y), z in zip(spots, heights)]
    return None


def instance(template, archetype, name, entity_id, pos, yaw, z_template):
    xml = template.replace("\n    ", "\n")[1:]
    xml = re.sub(r'("tplCreatureType" type="String">)[^<]+', rf"\g<1>{archetype}", xml)
    xml = re.sub(r'("hidName" type="String">)[^<]+', rf"\g<1>{name}", xml)
    xml = re.sub(r'("disEntityId" type="Int64">)\d+', rf"\g<1>{entity_id}", xml)
    for field in ("hidPos", "hidPos_precise"):
        xml = re.sub(rf'("{field}" type="Vector3">\s*<x>)[^<]+(</x>\s*<y>)[^<]+(</y>\s*<z>)[^<]+',
                     lambda m: f"{m.group(1)}{pos[0]:.2f}{m.group(2)}{pos[1]:.2f}{m.group(3)}{pos[2]:.4f}", xml)
    if '"hidAngles"' in xml:
        xml = re.sub(r'("hidAngles" type="Vector3">\s*<x>[^<]+</x>\s*<y>[^<]+</y>\s*<z>)[^<]+',
                     lambda m: f"{m.group(1)}{yaw}", xml)
    xml = re.sub(r'("hidHeightAbove" type="Float">)([^<]+)',
                 lambda m: f"{m.group(1)}{float(m.group(2)) - z_template + pos[2]:.6g}", xml)
    return xml


def main():
    levels_of = levels_by_sector()
    animals = {"w1": [], "w2": []}
    for (world, sector), level in sorted(levels_of.items()):
        fcb = LEVELS / level / "generated" / "worldsectors" / f"worldsector{sector}.data.fcb"
        if any(f"Animals.Quadrupeds.{g}".encode() in fcb.read_bytes() for g in GRAZERS):
            animals[world] += main_layer_grazers(decoded(level, sector))

    shutil.rmtree(LEVELS_OUT, ignore_errors=True)
    entity_id = FIRST_ID
    packs = {}
    for world, grazers in animals.items():
        packs[world] = groups(levels_of, world, grazers, PACKS)
        entity_id = write_groups(levels_of, world, packs[world], "Hyena", entity_id)

    for world in animals:
        for index, (x, y, z, zone) in enumerate(shoal_sites(levels_of, world)):
            name = f"DLC.FishShoal_{world}{index:02}"
            entity_id = write_flock(levels_of, world, "Animals.DLC.FishShoal", name, entity_id, (x, y, z), zone)
            print(f"{world}: shoal {index} at ({x}, {y}, {z:.1f}), zone {zone:.1f} m")

    for world in animals:
        for index, (_, _, spots) in enumerate(rock_sites(levels_of, world, "snake", SNAKES, SNAKE_SPACING, gap=ROCK_GAP,
                                                         rise=LEVEL)):
            entity_id = write_lone(levels_of, world, "Snake", index, spots[0], entity_id)

    flocks = {}
    for world, grazers in animals.items():
        flocks[world] = groups(levels_of, world, grazers, OSTRICH_FLOCKS, [centroid for centroid, _, _ in packs[world]])
        entity_id = write_groups(levels_of, world, flocks[world], "Ostrich", entity_id)

    for world, grazers in animals.items():
        taken = [centroid for centroid, _, _ in packs[world] + flocks[world]]
        entity_id = write_groups(levels_of, world, groups(levels_of, world, grazers, PRIDES, taken), "Lion", entity_id)

    for world in animals:
        for index, site in enumerate(crocodile_sites(levels_of, world)):
            entity_id = write_lone(levels_of, world, "Crocodile", index, site, entity_id)

    outcrop = {"rise": OUTCROP_RISE, "wild": REMOTE, "outcrop": OUTCROP}
    for world in animals:
        for index, (_, _, spots) in enumerate(rock_sites(levels_of, world, "leopard", LEOPARDS, LEOPARD_SPACING,
                                                         gap=LEOPARD_GAP, **outcrop)):
            entity_id = write_lone(levels_of, world, "Leopard", index, spots[0], entity_id)

    for world in animals:
        for index, (_, _, spots) in enumerate(waterside_sites(levels_of, world, "pig", SOUNDERS, SOUNDER_SPACING, 6, PACK,
                                                              SOUNDER_WATER)):
            entity_id = write_group(levels_of, world, "Bushpig", "pig", index, spots, entity_id)

    for world in animals:
        for index, site in enumerate(dog_sites(levels_of, world)):
            entity_id = write_lone(levels_of, world, "VillageDog", index, site, entity_id)

    for world in animals:
        for index, (_, _, spots) in enumerate(rock_sites(levels_of, world, "baboon", TROOPS, TROOP_SPACING, gap=TROOP_GAP,
                                                         members=TROOP, **outcrop)):
            entity_id = write_group(levels_of, world, "Baboon", "baboon", index, spots, entity_id)

    for world in animals:
        for index, site in enumerate(open_sites(levels_of, world, "tortoise", TORTOISES, TORTOISE_SPACING)):
            entity_id = write_lone(levels_of, world, "Tortoise", index, site, entity_id)

    for world in animals:
        for index, (_, _, spots) in enumerate(waterside_sites(levels_of, world, "crab", CRAB_GROUPS, CRAB_SPACING, 4,
                                                              CRAB_GROUP, CRAB_WATER)):
            entity_id = write_group(levels_of, world, "Crab", "crab", index, spots, entity_id)

    for world in animals:
        settlements = [p for (w, s), level in levels_of.items() if w == world for p in placed(level, s, SETTLED)]
        centres = sector_centres(levels_of, world)
        for kind, points, key, (count, spacing, height, zone) in (
                ("Crows", settlements, lambda p: zlib.crc32(f"crows{p[0]},{p[1]}".encode()), CROWS),
                ("Eagle", centres, lambda p: -(ground(levels_of, world, *p) or 0), EAGLES),
                ("Vultures", centres, lambda p: zlib.crc32(f"vultures{p[0]},{p[1]}".encode()), VULTURE_SKIES)):
            for index, (x, y, z) in enumerate(sky_sites(levels_of, world, points, key, count, spacing, height)):
                entity_id = write_flock(levels_of, world, f"Animals.DLC.{kind}", f"DLC.{kind}_{world}{index:02}",
                                        entity_id, (x, y, z), zone)
                print(f"{world}: {kind.lower()} {index} at ({x:.0f}, {y:.0f}, {z:.1f})")

    for world in animals:
        for index, (x, y, z, yaw) in enumerate(open_sites(levels_of, world, "carcass", CARCASSES, CARCASS_SPACING)):
            for part, (prop, dx, dy) in enumerate(CARCASS):
                pz = ground(levels_of, world, x + dx, y + dy) or z
                entity_id = write_lone(levels_of, world, "Carcass", index * 10 + part,
                                       (x + dx, y + dy, pz, (yaw + 37 * part) % 360), entity_id, prop)
            for member, angle in enumerate(range(0, 360, 360 // CARCASS_VULTURES)):
                vx, vy = x + 2.5 * math.cos(math.radians(angle)), y + 2.5 * math.sin(math.radians(angle))
                entity_id = write_lone(levels_of, world, "Vulture", index * 10 + member,
                                       (vx, vy, ground(levels_of, world, vx, vy) or z, (angle + 90) % 360), entity_id)
            entity_id = write_flock(levels_of, world, "Animals.DLC.Vultures", f"DLC.Vultures_{world}c{index}", entity_id,
                                    (x, y, z + 35.0), VULTURE_SKIES[3])


def write_group(levels_of, world, animal, kind, index, spots, entity_id):
    """Writes a group's members, numbered index * 10 + member; a spot without a yaw takes one `kind` scrambles."""
    for member, spot in enumerate(spots):
        if len(spot) == 3:
            spot = (*spot, zlib.crc32(f"{kind}{world}{index}{member}".encode()) % 360)
        entity_id = write_lone(levels_of, world, animal, index * 10 + member, spot, entity_id)
    return entity_id


def write_flock(levels_of, world, archetype, name, entity_id, pos, zone):
    """Writes a flock, a shoal or birds, at `pos` with its zone's height; returns the next free id."""
    x, y, z = pos
    xml = FLOCK.format(archetype=archetype, name=name, entity_id=entity_id, x=x, y=y, z=z, zone=zone)
    write_entity(levels_of, world, (x, y), name, entity_id, xml)
    return entity_id + 1


def write_lone(levels_of, world, animal, index, site, entity_id, archetype=None):
    """Writes one animal, or a prop of `archetype`, on its own at (x, y, z, yaw); returns the next free id."""
    x, y, z, yaw = site
    name = f"DLC.{animal}_{world}{index:02}"
    xml = LONE.format(archetype=archetype or f"Animals.DLC.{animal}", name=name, entity_id=entity_id, x=x, y=y, z=z,
                      yaw=yaw)
    write_entity(levels_of, world, (x, y), name, entity_id, xml)
    print(f"{world}: {animal.lower()} {index} at ({x:.0f}, {y:.0f}, {z:.1f})")
    return entity_id + 1


def groups(levels_of, world, grazers, count, taken=()):
    """Up to `count` groups of three beside the biggest herds, (herd centre, its members, the three positions),
    SPACING from each other and OSTRICH_APART from the herd centres `taken`."""
    found = []
    for centroid, members in herds(grazers):
        if len(found) == count:
            break
        if (any(math.dist(centroid, f[0]) < SPACING for f in found)
                or any(math.dist(centroid, c) < OSTRICH_APART for c in taken)):
            continue
        if site := pack_site(levels_of, world, centroid, members):
            found.append((centroid, members, site))
    return found


def write_groups(levels_of, world, found, animal, entity_id):
    """Writes each group's animals as copies of the nearest grazer's instance; returns the next free id."""
    for index, (centroid, members, site) in enumerate(found):
        for member, pos in enumerate(site):
            nearest = min(members, key=lambda m: math.dist(m[1][:2], pos[:2]))
            name = f"DLC.{animal}_{world}{index}{member}"
            yaw = zlib.crc32(name.encode()) % 360
            xml = instance(nearest[2], f"Animals.DLC.{animal}", name, entity_id, pos, yaw, nearest[1][2])
            write_entity(levels_of, world, pos, name, entity_id, xml)
            entity_id += 1
        print(f"{world}: {animal.lower()} group {index} at ({site[0][0]:.0f}, {site[0][1]:.0f}) beside {len(members)} "
              f"{'/'.join(sorted({m[0] for m in members}))}")
    return entity_id


def write_entity(levels_of, world, pos, name, entity_id, xml):
    """Writes an entity as a fragment of the world sector it stands in."""
    sector = sector_of(pos[0], pos[1])
    folder = LEVELS_OUT / levels_of[(world, sector)] / "generated" / "worldsectors" / f"worldsector{sector}.data.fcb"
    folder.mkdir(parents=True, exist_ok=True)
    (folder / f"{name.lower()}.{entity_id}.xml").write_bytes(xml.encode("utf-8"))


main()
