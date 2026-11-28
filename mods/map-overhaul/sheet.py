"""The sheet as a model: printed at render_map's scale to its trimmed edge, open in 3x3 panels, each a flat
rigid part on a hinge bone at its fold, so the clips can bow and flex the side columns by turning their
hinges and the paper creases sharply there; the top-right panel's outer corner hangs back a little, as paper
does under its own weight. Loops of paper on bones of their own make the bends a folded map shows at its
edges, which the plugin sets on the stacked sheets. The centre panel is the map's root bone's middle, the middle
row's and column's hang on it, and the corners on the middle row's. The side columns rest a few degrees
toward the eye and the rows flat, so the creases across the columns stay closed as they bow. The map's four
corner bones stay, at the sheet's corners, for the strategy, and a FORMAT bone carries the bank's word on
how the sheet is held. The front draws the whole sheet, the back plain paper.

Built into a copy of the map's pack; the mesh is left with no material for `fc2model add-material` to add
the sheet's own as its first. The model's box and each node's place in it go to <nodes.json>, for the
archetype.

    python sheet.py <map.fc2model> <out.fc2model> <nodes.json>
"""
import json
import math
import sys
import zipfile
import zlib

import render_map

SOURCE, TARGET, PLACES = sys.argv[1], sys.argv[2], sys.argv[3]
MODEL = "graphics/objects/mapcompass/sheet/sheet.xbg"
RIG = "graphics/objects/mapcompass/sheet/sheet_ref.skeleton"

SIZE = (render_map.EDGE[1] - render_map.EDGE[0]) / render_map.SCALE
PANEL = SIZE / 3
CENTRE = [0.0, 0.0, 0.0]
# The cells across a panel's front.
CELLS = 16
# The panel whose outer corner hangs back under its own weight, how far back its tip hangs and how far in from
# it the paper curls, metres: sheet.h's kHangingPanel, kHangDepth and kHangLength, which place its icons.
HANGING = "PanelTR"
HANG_DEPTH, HANG_LENGTH = 0.04, 0.14
# The bends a folded map shows at its stacked sheets' edges, badly folded: each a loop of paper from a sheet's
# edge round to the next sheet behind it, printed outside as the map goes on round a fold, by its name how far
# it bulges past the edge at its left end and its right and how far it puffs forward, metres, and where on the
# picture its print starts, across and up. fold.cpp sets each on its sheet in the stack and hides them while
# the map is open; BEND_GAP is its kGap, how far apart the stacked sheets lie.
BENDS = {"BendB1": (0.014, 0.022, 0.007, 1 / 3, 1 / 3), "BendT1": (0.018, 0.011, 0.006, 0.0, 2 / 3),
         "BendB2": (0.024, 0.015, 0.008, 2 / 3, 1 / 3), "BendT2": (0.012, 0.020, 0.006, 1 / 3, 2 / 3)}
BEND_GAP = 0.0025
BEND_STEPS = 12
# A spot of plain paper on the sheet, for the backs: its top-left margin.
BLANK = (0.02, 0.98)
# How far the markers stand in front of the paper, as on the map.
MARKER_LIFT = 0.004

H = PANEL / 2
# Each panel: its parent, its hinge in the parent's frame, the axis and degrees it turns about there, and
# where it lies from its hinge, x then y. A positive turn about y brings a left panel's outer edge toward
# the eye, about x tips a top panel back.
PANELS = {
    "PanelC": ("Map", CENTRE, None, 0, (-H, H), (-H, H)),
    "PanelT": ("PanelC", [0, H, 0], None, 0, (-H, H), (0, PANEL)),
    "PanelB": ("PanelC", [0, -H, 0], None, 0, (-H, H), (-PANEL, 0)),
    "PanelL": ("PanelC", [-H, 0, 0], "y", 6, (-PANEL, 0), (-H, H)),
    "PanelR": ("PanelC", [H, 0, 0], "y", -6, (0, PANEL), (-H, H)),
    "PanelTL": ("PanelT", [-H, 0, 0], "y", 6, (-PANEL, 0), (0, PANEL)),
    "PanelTR": ("PanelT", [H, 0, 0], "y", -6, (0, PANEL), (0, PANEL)),
    "PanelBL": ("PanelB", [-H, 0, 0], "y", 6, (-PANEL, 0), (-PANEL, 0)),
    "PanelBR": ("PanelB", [H, 0, 0], "y", -6, (0, PANEL), (-PANEL, 0)),
}
CORNERS = {
    "UpperLeftCorner": (-1, 1), "LowerLeftCorner": (-1, -1), "LowerRightCorner": (1, -1), "UpperRightCorner": (1, 1),
}
# A bone with no paper on it whose offset from the root a bank keys to tell the plugin how the sheet is carried,
# as hold.py keys it.
FORMAT = "Format"


def turn(axis, degrees):
    """[x, y, z, w] of a turn about the x or y axis."""
    half = math.radians(degrees) / 2
    if axis is None:
        return [0.0, 0.0, 0.0, 1.0]
    return [math.sin(half), 0.0, 0.0, math.cos(half)] if axis == "x" else [0.0, math.sin(half), 0.0, math.cos(half)]


def multiply(a, b):
    ax, ay, az, aw = a
    bx, by, bz, bw = b
    return [aw * bx + ax * bw + ay * bz - az * by, aw * by - ax * bz + ay * bw + az * bx,
            aw * bz + ax * by - ay * bx + az * bw, aw * bw - ax * bx - ay * by - az * bz]


def rotate(q, v):
    x, y, z, w = q
    t = [2 * (y * v[2] - z * v[1]), 2 * (z * v[0] - x * v[2]), 2 * (x * v[1] - y * v[0])]
    return [v[0] + w * t[0] + (y * t[2] - z * t[1]), v[1] + w * t[1] + (z * t[0] - x * t[2]),
            v[2] + w * t[2] + (x * t[1] - y * t[0])]


def sphere(low, high):
    return ([(lo + hi) / 2 for lo, hi in zip(low, high)],
            math.sqrt(sum(((hi - lo) / 2) ** 2 for lo, hi in zip(low, high))))


def sheet_origin(name):
    """Where the panel's hinge lies on the flat sheet, from the sheet's centre."""
    parent, hinge = PANELS[name][0], PANELS[name][1]
    if parent == "Map":
        return [0.0, 0.0]
    origin = sheet_origin(parent)
    return [origin[0] + hinge[0], origin[1] + hinge[1]]


def samples(low, high):
    return [low + (high - low) * i / CELLS for i in range(CELLS + 1)]


def hang(name, x, y):
    """How far behind its plane the panel's paper lies at (x, y) in its hinge's frame, and its slope either way:
    on the hanging panel, back as the square of how far past the curl's line across the corner it is."""
    past = (x + y - (2 * PANEL - HANG_LENGTH)) / HANG_LENGTH if name == HANGING else 0.0
    if past <= 0.0:
        return 0.0, 0.0
    return -HANG_DEPTH * past * past, -2 * HANG_DEPTH * past / HANG_LENGTH


def panel(name):
    """The panel's front and back in its hinge's frame, flat but where it hangs: positions, uvs, normals and
    triangles of each."""
    (x0, x1), (y0, y1) = PANELS[name][4], PANELS[name][5]
    ox, oy = sheet_origin(name)
    xs, ys = samples(x0 + ox, x1 + ox), samples(y0 + oy, y1 + oy)
    front = {"positions": [], "uvs": [], "normals": [], "indices": []}
    back = {"positions": [], "uvs": [], "normals": [], "indices": []}
    for s in xs:
        for y in ys:
            depth, slope = hang(name, s - ox, y - oy)
            local = [s - ox, y - oy, depth]
            length = math.sqrt(2 * slope * slope + 1)
            normal = [-slope / length, -slope / length, 1 / length]
            front["positions"] += local
            front["uvs"] += [s / SIZE + 0.5, y / SIZE + 0.5]
            front["normals"] += normal
            back["positions"] += local
            back["uvs"] += list(BLANK)
            back["normals"] += [-n for n in normal]
    knit(front, back, len(xs), len(ys))
    return front, back


def knit(front, back, columns, rows):
    """The triangles of a grid of points, column by column: the front clockwise seen from the side its
    normals face, the back the other way round."""
    for i in range(columns - 1):
        for j in range(rows - 1):
            a = i * rows + j
            b, c, d = a + 1, a + rows + 1, a + rows
            front["indices"] += [a, b, c, c, d, a]
            back["indices"] += [a, c, b, c, a, d]


def bend(name):
    """The bend's outside and inside in its bone's frame, the bone on the sheet's edge at its middle: from the
    sheet there out past the edge along -y and round to BEND_GAP behind, bulging further at one end; its print
    running on down the picture from where BENDS starts it, as far as the loop has come round."""
    left, right, puff, across, up = BENDS[name]
    outside = {"positions": [], "uvs": [], "normals": [], "indices": []}
    inside = {"positions": [], "uvs": [], "normals": [], "indices": []}
    for i, x in enumerate(samples(-PANEL / 2, PANEL / 2)):
        reach = left + (right - left) * i / CELLS
        come, last = 0.0, None
        for j in range(BEND_STEPS + 1):
            t = math.pi * j / BEND_STEPS
            y, z = -reach * math.sin(t), -BEND_GAP / 2 * (1 - math.cos(t)) + puff * math.sin(t)
            dy, dz = -reach * math.cos(t), -BEND_GAP / 2 * math.sin(t) + puff * math.cos(t)
            come += math.hypot(y - last[0], z - last[1]) if last else 0.0
            last = (y, z)
            length = math.hypot(dy, dz)
            normal = [0.0, dz / length, -dy / length]
            print_at = [across + (x + PANEL / 2) / SIZE, up - come / SIZE]
            for face, facing, uv in ((outside, normal, print_at), (inside, [-n for n in normal], list(BLANK))):
                face["positions"] += [x, y, z]
                face["uvs"] += uv
                face["normals"] += facing
    # The loop runs the other way round from a panel's grid, so its outside takes the back's winding.
    knit(inside, outside, CELLS + 1, BEND_STEPS + 1)
    return outside, inside


with zipfile.ZipFile(SOURCE) as pack:
    files = {name: pack.read(name) for name in pack.namelist()}
template = json.loads(files["model/mesh.json"])
rig = json.loads(files["model/rig.json"])
root_bone = rig["bones"][0]

# The root, the four corners, the panels, FORMAT and the bends, in that order; each bone's links follow from
# its parent.
names = ["Map"] + list(CORNERS) + list(PANELS) + [FORMAT] + list(BENDS)
parents = [None] + ["Map"] * len(CORNERS) + [PANELS[n][0] for n in PANELS] + ["Map"] * (1 + len(BENDS))
local = {name: ([0.0, 0.0, 0.0], [0.0, 0.0, 0.0, 1.0]) for name in ["Map", FORMAT] + list(BENDS)}
for corner, (sx, sy) in CORNERS.items():
    local[corner] = ([CENTRE[0] + sx * SIZE / 2, CENTRE[1] + sy * SIZE / 2, CENTRE[2] + MARKER_LIFT], [0.0, 0.0, 0.0, 1.0])
for name, (parent, hinge, axis, degrees, _, _) in PANELS.items():
    local[name] = (list(hinge), turn(axis, degrees))

nodes, bones = [], []
for index, (name, parent) in enumerate(zip(names, parents)):
    parent_index = names.index(parent) if parent else None
    children = [k for k, p in enumerate(parents) if p == name]
    later = [k for k, p in enumerate(parents) if p == parent and k > index] if parent else []
    translation, rotation = local[name]
    nodes.append({"name": name, "parent": 4294967295 if parent is None else parent_index, "rotation": rotation,
                  "translation": translation, "scale": [1, 1, 1], "skin_index": -1, "extent": 0})
    bones.append(dict(root_bone, name=name, name_hash=zlib.crc32(name.encode()), id=index,
                      parent=65535 if parent is None else parent_index,
                      first_child=children[0] if children else 65535, next_sibling=later[0] if later else 65535,
                      child_to_parent=[-c for c in rotation], local_offset=translation,
                      length=math.sqrt(sum(c * c for c in translation)),
                      animated_translation=1 if parent is None or name == FORMAT else 0))

places = {}
for name, parent in zip(names, parents):
    translation, rotation = local[name]
    if parent is None:
        places[name] = (translation, rotation)
    else:
        position, facing = places[parent]
        places[name] = ([a + b for a, b in zip(position, rotate(facing, translation))], multiply(facing, rotation))

parts, geometry = [], []
box_low, box_high = [1e9] * 3, [-1e9] * 3
for name, (front, back) in [(n, panel(n)) for n in PANELS] + [(n, bend(n)) for n in BENDS]:
    positions, uvs, normals, indices = [], [], [], []
    for face in (front, back):
        base = len(positions) // 3
        positions += face["positions"]
        uvs += face["uvs"]
        normals += face["normals"]
        indices += [base + k for k in face["indices"]]
    count = len(positions) // 3
    lows = [min(positions[i::3]) for i in range(3)]
    highs = [max(positions[i::3]) for i in range(3)]
    centre, radius = sphere(lows, highs)
    parts.append({"name": name + "_LOD0", "lod_metric": 10, "bounds": centre + [radius] + lows + highs,
                  "placement_node": names.index(name),
                  "clusters": [{"material_index": 0, "flags": 3018, "palette": [-1] * 48}]})
    geometry.append({"buffer": 0, "part": len(parts) - 1, "cluster": 0, "vertex_count": count,
                     "positions": positions, "uvs": uvs, "uvs1": [-1.0000305, 2.0000305] * count, "normals": normals,
                     "tangents": [1.0, 0.0, 0.0] * count, "binormals": [0.0, 1.0, 0.0] * count,
                     "colours": [1.0] * (count * 4), "indices": indices})
    position, facing = places[name]
    for i in range(0, len(positions), 3):
        p = [a + b for a, b in zip(position, rotate(facing, positions[i:i + 3]))]
        box_low = [min(a, b) for a, b in zip(box_low, p)]
        box_high = [max(a, b) for a, b in zip(box_high, p)]

centre, radius = sphere(box_low, box_high)
for node in nodes:
    node["extent"] = radius * radius
json.dump({"box": box_low + box_high,
           "nodes": {name: (position, [facing[3], facing[0], facing[1], facing[2]])
                     for name, (position, facing) in places.items()}}, open(PLACES, "w"), indent=1)

mesh = dict(template, materials=[], box=box_low + box_high, sphere=centre + [radius], nodes=nodes,
            parts=parts, lods=[{"distance": 10, "buffer_flags": [3018], "geometry": geometry}])
rig["bones"] = bones
manifest = json.loads(files["manifest.json"])
manifest["model"] = MODEL
for entry in manifest["entries"]:
    if entry["file"] == "model/mesh.json":
        entry["path"] = MODEL
    elif entry["file"] == "model/rig.json":
        entry["path"] = RIG
files["manifest.json"] = json.dumps(manifest, indent=2).encode()
files["model/mesh.json"] = json.dumps(mesh).encode()
files["model/rig.json"] = json.dumps(rig).encode()
with zipfile.ZipFile(TARGET, "w", zipfile.ZIP_DEFLATED) as pack:
    for name, data in files.items():
        pack.writestr(name, data)
print("sheet: %.3f m in 3x3, box %s..%s" % (SIZE, [round(v, 3) for v in box_low], [round(v, 3) for v in box_high]))
