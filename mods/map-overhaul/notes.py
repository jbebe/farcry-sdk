# The previous owner's notes over the sheet in blue ballpoint: G.P. at each guard post, the safe houses,
# arms dealers and bus stops, and the places by the names the game gives them.
import itertools
import urllib.request
import zlib
from pathlib import Path

import numpy as np
from matplotlib.font_manager import FontProperties

HERE = Path(__file__).resolve().parent
# A Google font under the SIL Open Font License, fetched once into work/.
HANDWRITING = "https://raw.githubusercontent.com/google/fonts/main/ofl/nothingyoucoulddo/NothingYouCouldDo.ttf"
BALLPOINT = "#1d3b8f"
# Arms dealers are found by their shop building: the one by Mike's Bar has no WeaponShop marker.
SHOP = "weaponshopbld_01.xbg"

# What the game's own text says of each named place, by world and by its detail map's texture
# (docs/docs/lore/places.md).
REMARKS = {"world1": {
    "town": "both factions keep offices here\none hotel still open",
    "mikesplace": "Mike's Bar - expat bar,\ncontractors",
    "slaughterhouse": "Slaughter House - UFLL camp",
    "fishingcamp": "Fresh Fish - UFLL",
    "arena": "Cock-Fights - APR",
    "lumberyard": "Lumber - APR",
    "fishing_village": "boats refuel here",
    "fuel_depot": "UFLL hold it",
    "railyard": "North Railyard - gas tank cars",
    "ranch": "Cattle Xing",
    "fool_errand": "lodge",
    "old_fort": "the legion fort",
    "villa": "\"Private Property\"",
    "greenhouses": "OGC - APR guard it",
    "gncamp": "police chief",
    "junkyard": "Scrap Salvage -\nUFLL motor pool",
    "w1d3_chem_depot": "Claes Products - old chem dump",
    "w1d3_airstrip": "Airfield - crop duster",
    "w1d4_shantytown": "shanty town",
}, "world2": {
    "capital": "Port Selao - cease-fire\nboth warlords' HQs",
    "crossroads": "split between the factions",
    "dogonvillage": "APR - artemisia kilns",
    "dogonring": "Tambossa's base",
    "outpost": "APR outpost",
    "borderpost": "old border crossing",
    "crashsite": "Hind wreck - 500 lb bomb",
    "polytechnique": "APR bomb-making",
    "airport": "relief drops land here",
    "diamondmine": "TaeMoCo - a sham",
    "dusttown": "dried up -\nLiberation Radio",
    "pipeline": "M-S Pipeline -\nlake water sold abroad",
    "brewery": "Seko Brewery - Mbantuwe",
    "mikesplace2": "Marina bar",
    "lz": "LZ - chopper",
}}


def handwriting():
    path = HERE / "work/fonts" / HANDWRITING.rsplit("/", 1)[1]
    if not path.exists():
        path.parent.mkdir(parents=True, exist_ok=True)
        urllib.request.urlretrieve(HANDWRITING, path)
    return FontProperties(fname=path)


HAND = handwriting()


def rng(key):
    return np.random.default_rng(zlib.crc32(key.encode()))


def hand(ax, x, y, s, size, key, ha="left", va="center", gid="ink"):
    tilt = rng(key).uniform(-4, 4)
    return ax.text(x, y, s, fontproperties=HAND, fontsize=size * 72 / 100, color=BALLPOINT, ha=ha, va=va,
                   rotation=tilt, rotation_mode="anchor", linespacing=1.0, zorder=30, gid=gid)


def remark(ax, world, place, anchors, y, scale, symbols):
    # Anchors are where the remark may start, best first: an x and the alignment that goes with it.
    said = REMARKS[world].get(place)
    if said:
        x, ha = anchors[0]
        text = hand(ax, x, y, said, 34 * symbols, place, ha=ha, va="top" if "\n" in said else "center",
                    gid="ink-remark")
        text.anchors = anchors


def stroke(ax, points, width, key, m=1):
    jitter = rng(key).normal(0, 0.5 * m, np.shape(points))
    line, = ax.plot(*(np.asarray(points) + jitter).T, color=BALLPOINT, linewidth=width, solid_capstyle="round",
                    solid_joinstyle="round", zorder=29, gid="ink")
    line.set_sketch_params(0.8, 40, 3)


def ring(ax, x, y, r, width, key, m=1):
    g = rng(key)
    a = np.linspace(0, 2 * np.pi + g.uniform(0.3, 0.6), 60) + g.uniform(0, 2 * np.pi)
    wobble = 1 + 0.06 * np.sin(a * 2 + g.uniform(0, 6))
    stroke(ax, np.c_[x + r * wobble * np.cos(a), y + r * 0.85 * wobble * np.sin(a)], width, key, m)


def untangle(ax, scale):
    # Each remark takes the first of its anchors, a little higher or lower, that clears the printed names,
    # the marks and the remarks before it; if none does, it stays where it was written.
    renderer = ax.figure.canvas.get_renderer()
    notes = [t for t in ax.texts if (t.get_gid() or "").startswith("ink")]
    taken = [t.get_window_extent(renderer) for t in ax.texts if t.get_zorder() == 20]
    taken += [t.get_window_extent(renderer) for t in notes if t.get_gid() == "ink"]
    for t in (t for t in notes if t.get_gid() == "ink-remark"):
        y = t.get_position()[1]
        height = t.get_window_extent(renderer).height / scale
        for (x, ha), dy in itertools.product(t.anchors, (0, 0.5, -0.5, 1, -1)):
            t.set_position((x, y + dy * height))
            t.set_horizontalalignment(ha)
            box = t.get_window_extent(renderer)
            if not any(box.overlaps(b) for b in taken):
                break
        else:
            t.set_position((t.anchors[0][0], y))
            t.set_horizontalalignment(t.anchors[0][1])
            box = t.get_window_extent(renderer)
        taken.append(box)


def draw(ax, entities, scale, symbols, px):
    # The marks are sized like the lettering, in pixels of the sheet at 1 m a pixel; m turns those into metres.
    m = symbols / scale
    for e in entities:
        name = e["name"] or ""
        x, y = e["pos"][:2]
        key = f"{name}{x:.0f}{y:.0f}"
        if (e.get("model") or "").lower().endswith(SHOP):
            ring(ax, x, y, 16 * m, px(1.8), key, m)
            hand(ax, x + 22 * m, y + 14 * m, "A.D.", 30 * symbols, key)
        elif e["file"] != "mapsdata":
            continue
        elif name.startswith("Objectives.PGP."):
            r = 20 * m
            stroke(ax, [[x, y + r], [x + r, y], [x, y - r], [x - r, y], [x, y + r * 1.1]], px(2.2), key, m)
            hand(ax, x + r + 8 * m, y, "G.P.", 38 * symbols, key)
        elif name.startswith("SafeHouse_"):
            r = 9 * m
            stroke(ax, [[x - r, y - r], [x + r, y - r], [x + r, y + r * 0.4], [x, y + r * 1.3],
                        [x - r, y + r * 0.4], [x - r, y - r * 1.1]], px(1.8), key, m)
            hand(ax, x + r + 8 * m, y - 2 * m, "S.H.", 30 * symbols, key)
        elif name.startswith("Objectives.BusStation"):
            ring(ax, x, y, 16 * m, px(1.8), key, m)
            hand(ax, x + 22 * m, y + 14 * m, "bus", 30 * symbols, key)

    hand(ax, 1000, 4160 + 235, "G.P. guard post      S.H. safe house      A.D. arms dealer", 40 * symbols, "key")
    untangle(ax, scale)
