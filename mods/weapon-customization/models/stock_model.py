"""Editing a weapon's .fc2model mesh document: lifting mesh islands out of FRAME's LOD0 into new parts,
turning a copy of them about a hinge, and fitting a donor model onto the muzzle.

A new part rides an existing node and no node is added: no weapon's vertices are skinned (every cluster
palette is empty), so a part follows the bone its node and its descriptor's boneName name.

The pack's mesh JSON is edited directly (no Blender), so every vertex channel of the lifted triangles,
and every other part and LOD, stays exactly as retail has it. Vertices are node-local: a part's points
are placed by its node's rotation and translation, which this module applies and undoes.
"""
import copy
import importlib.util
import os
import sys
import types

import numpy as np

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", ".."))
ADDON = os.path.join(REPO, "tools", "BlenderFC2", "addon")
# Per-vertex channels of a geometry entry and their floats per vertex.
CHANNELS = {"positions": 3, "uvs": 2, "uvs1": 2, "normals": 3, "tangents": 3, "binormals": 3, "colours": 4}
# The channels that are directions and turn with the part.
DIRECTIONS = ("normals", "tangents", "binormals")


def load_pack_module():
    """The add-on's pack.py, loaded without its package (whose __init__ needs Blender)."""
    spec = importlib.util.spec_from_file_location("fc2pack", os.path.join(ADDON, "pack.py"))
    module = importlib.util.module_from_spec(spec)
    sys.modules["fc2pack"] = module
    spec.loader.exec_module(module)
    return module


def load_mesh(path):
    """The mesh document of the .fc2model pack at `path`."""
    return load_pack_module().Pack.load(path).mesh()


def material_of(mesh, part_i, geometry):
    """The material game path a geometry entry of part `part_i` draws with."""
    return mesh["materials"][mesh["parts"][part_i]["clusters"][geometry["cluster"]]["material_index"]]


def rotation_matrix(q):
    x, y, z, w = q
    n = (x * x + y * y + z * z + w * w) ** 0.5
    x, y, z, w = x / n, y / n, z / n, w / n
    return np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
                     [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
                     [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])


def axis_rotation(axis, degrees):
    """The matrix turning degrees about a unit axis (right-handed)."""
    a = np.asarray(axis, float)
    a /= np.linalg.norm(a)
    t = np.radians(degrees)
    k = np.array([[0, -a[2], a[1]], [a[2], 0, -a[0]], [-a[1], a[0], 0]])
    return np.eye(3) + np.sin(t) * k + (1 - np.cos(t)) * k @ k


class Node:
    """A part's node: points in node space map to model space by `rot @ p + t`."""

    def __init__(self, record):
        self.rot = rotation_matrix(record["rotation"])
        self.t = np.array(record["translation"], float)

    def to_model(self, points):
        return points @ self.rot.T + self.t

    def to_local(self, points):
        return (points - self.t) @ self.rot


def part_index(mesh, name):
    return next(i for i, p in enumerate(mesh["parts"]) if p["name"] == name)


def node_index(mesh, name):
    return next(i for i, n in enumerate(mesh["nodes"]) if n["name"] == name)


def node_of(mesh, part):
    if part["placement_node"] >= len(mesh["nodes"]):
        return Node({"rotation": [0, 0, 0, 1], "translation": [0, 0, 0]})
    return Node(mesh["nodes"][part["placement_node"]])


def lod0_geometry(mesh, part_i):
    return [g for g in mesh["lods"][0]["geometry"] if g["part"] == part_i]


def weld_islands(points, indices, tolerance=2e-4):
    """Connected-component label per triangle, vertices welded by position."""
    keys = {}
    ids = np.array([keys.setdefault(tuple(k), len(keys))
                    for k in np.round(points / tolerance).astype(np.int64)])
    parent = list(range(len(keys)))

    def find(a):
        while parent[a] != a:
            parent[a] = parent[parent[a]]
            a = parent[a]
        return a

    for a, b, c in ids[indices]:
        parent[find(b)] = find(a)
        parent[find(c)] = find(a)
    return np.array([find(ids[i[0]]) for i in indices])


class IslandSet:
    """FRAME_LOD0's triangles labelled by island in model space, per cluster."""

    def __init__(self, mesh, part_name="FRAME_LOD0"):
        self.mesh = mesh
        self.part_i = part_index(mesh, part_name)
        self.node = node_of(mesh, mesh["parts"][self.part_i])
        self.geoms = lod0_geometry(mesh, self.part_i)
        self.model = []
        self.tris = []
        self.labels = []
        for g in self.geoms:
            points = self.node.to_model(np.array(g["positions"]).reshape(-1, 3))
            tris = np.array(g["indices"]).reshape(-1, 3)
            self.model.append(points)
            self.tris.append(tris)
            self.labels.append(weld_islands(points, tris))

    def islands(self):
        """(cluster slot, label, triangle count, bbox min, bbox max) for every island."""
        found = []
        for slot, (points, tris, labels) in enumerate(zip(self.model, self.tris, self.labels)):
            for label in np.unique(labels):
                corners = points[tris[labels == label].ravel()]
                found.append((slot, label, int((labels == label).sum()), corners.min(0), corners.max(0)))
        return found

    def pick(self, signatures, tolerance=6e-4):
        """Per cluster slot, the boolean triangle mask of the islands matching (tris, xmin, ymin, zmin)
        signatures. Every signature must match exactly one island."""
        masks = [np.zeros(len(t), bool) for t in self.tris]
        for sig in signatures:
            hits = [(slot, label) for slot, label, count, low, _ in self.islands()
                    if count == sig[0] and np.all(np.abs(low - np.array(sig[1:4])) < tolerance)]
            if len(hits) != 1:
                raise SystemExit("island %s matched %d times" % (sig, len(hits)))
            slot, label = hits[0]
            masks[slot] |= self.labels[slot] == label
        return masks

    def select(self, box, extra=()):
        """Per cluster slot, the mask of the islands whose box lies inside `box` = (ymin, ymax, zmin) in model
        space, plus those matching the `extra` signatures."""
        y0, y1, z0 = box
        masks = [np.zeros(len(t), bool) for t in self.tris]
        for slot, label, _, low, high in self.islands():
            if low[1] >= y0 and high[1] <= y1 and low[2] >= z0:
                masks[slot] |= self.labels[slot] == label
        for slot, mask in enumerate(self.pick(extra)):
            masks[slot] |= mask
        return masks

    def cut(self, spec):
        """`select`'s masks for a dict of its arguments, `pick`'s for a list of signatures."""
        return self.select(**spec) if isinstance(spec, dict) else self.pick(spec)


def subset(geometry, keep_tris):
    """A geometry entry holding only the triangles in the mask, vertices compacted in order."""
    tris = np.array(geometry["indices"]).reshape(-1, 3)[keep_tris]
    used = np.unique(tris)
    remap = np.full(geometry["vertex_count"], -1, np.int64)
    remap[used] = np.arange(len(used))
    out = {k: v for k, v in geometry.items() if k not in CHANNELS and k != "indices"}
    for key, stride in CHANNELS.items():
        if key in geometry:
            out[key] = np.array(geometry[key]).reshape(-1, stride)[used].ravel().tolist()
    out["vertex_count"] = int(len(used))
    out["indices"] = remap[tris].ravel().tolist()
    return out


def turn(geometry, node, turns, owner):
    """The geometry with each piece turned in model space, back in node space. `owner` is the piece each vertex
    belongs to and `turns` a (rotation, pivot) per piece, or None for a piece that stays."""
    out = copy.deepcopy(geometry)
    model = node.to_model(np.array(geometry["positions"]).reshape(-1, 3))
    directions = {key: np.array(geometry[key]).reshape(-1, 3) for key in DIRECTIONS if key in geometry}
    for piece, spin in enumerate(turns):
        if spin is None:
            continue
        rotation, pivot = spin
        rows = owner == piece
        model[rows] = (model[rows] - pivot) @ rotation.T + pivot
        local = node.rot.T @ rotation @ node.rot
        for vectors in directions.values():
            vectors[rows] = vectors[rows] @ local.T
    out["positions"] = node.to_local(model).ravel().tolist()
    for key, vectors in directions.items():
        out[key] = vectors.ravel().tolist()
    return out


def bounds(points):
    """A part's ten floats: sphere centre and radius, then the box (the add-on's fit)."""
    low, high = points.min(0), points.max(0)
    centre = (low + high) / 2
    radius = np.linalg.norm(points - centre, axis=1).max()
    return [float(v) for v in [*centre, radius, *low, *high]]


def reach_along_bore(mesh, name, reach):
    """Grow the named part's box `reach` metres both ways along y, the bore, and its sphere round the box."""
    part = mesh["parts"][part_index(mesh, name)]
    low, high = np.array(part["bounds"][4:7]), np.array(part["bounds"][7:10])
    low[1] -= reach
    high[1] += reach
    centre = (low + high) / 2
    part["bounds"] = [float(v) for v in [*centre, np.linalg.norm(high - centre), *low, *high]]


def add_part(mesh, name, node_index, geometries, donor_part):
    """A new LOD0 part drawn by the given per-cluster geometries (list of (cluster, geometry))."""
    index = len(mesh["parts"])
    clusters = []
    for slot, (cluster, geometry) in enumerate(geometries):
        clusters.append({"material_index": cluster["material_index"], "flags": cluster["flags"],
                         "palette": list(cluster["palette"])})
        geometry["part"] = index
        geometry["cluster"] = slot
        mesh["lods"][0]["geometry"].append(geometry)
    points = np.concatenate([np.array(g["positions"]).reshape(-1, 3) for _, g in geometries])
    mesh["parts"].append({"name": name, "lod_metric": donor_part["lod_metric"], "bounds": bounds(points),
                          "placement_node": node_index, "clusters": clusters})
    return index


# A part's stand-in at every LOD tier from this one up: STUB_TRIS degenerate triangle(s).
STUB_FROM_TIER, STUB_TRIS = 1, 1


def stub_geometry(geometry):
    """The geometry entry as a degenerate stub: its first vertex three times."""
    stub = dict(geometry)
    for channel, width in CHANNELS.items():
        if channel in stub:
            stub[channel] = stub[channel][:width] * 3
    stub.update(vertex_count=3, indices=[0, 1, 2])
    return stub


def parts_only(mesh, names):
    """A copy of `mesh` cut down to a parts file holding the named parts, which the engine finds by name and part per
    LOD tier: each is `<name>_LOD0` in full and `<name>_LOD<n>` a stub at every other tier, with the gun's nodes, LOD
    distances and metrics kept and the materials the parts use. `mesh` is left as it was."""
    tiers = len(mesh["lods"])
    metrics = [mesh["parts"][part_index(mesh, "FRAME_LOD%d" % tier)]["lod_metric"] for tier in range(tiers)]
    full = {name: (mesh["parts"][part_index(mesh, name + "_LOD0")],
                   lod0_geometry(mesh, part_index(mesh, name + "_LOD0"))) for name in names}
    used = sorted({c["material_index"] for part, _ in full.values() for c in part["clusters"]})
    remap = {m: i for i, m in enumerate(used)}
    parts = []
    lods = [[] for _ in range(tiers)]
    for name, (part, geometries) in full.items():
        stub = stub_geometry(next(g for g in geometries if g["cluster"] == 0))
        for tier in range(tiers):
            clusters = part["clusters"] if tier < STUB_FROM_TIER else part["clusters"][:1]
            tier_part = dict(part, name="%s_LOD%d" % (name, tier), lod_metric=metrics[tier],
                             clusters=[dict(c, material_index=remap[c["material_index"]]) for c in clusters])
            tier_geometries = geometries if tier < STUB_FROM_TIER else [stub]
            lods[tier] += [dict(g, part=len(parts)) for g in tier_geometries]
            parts.append(tier_part)
    return dict(mesh, parts=parts, materials=[mesh["materials"][m] for m in used],
                lods=[dict(lod, geometry=geometries) for lod, geometries in zip(mesh["lods"], lods)])


def material_index(mesh, path):
    for i, m in enumerate(mesh["materials"]):
        if m.lower() == path.lower():
            return i
    mesh["materials"].append(path)
    return len(mesh["materials"]) - 1


def add_pieces(mesh, name, carrier, pieces, host_part="FRAME_LOD0", flags=None):
    """The model-space pieces (the dicts sights.py documents) as a new LOD0 part riding `carrier`'s node, one cluster
    per material, with the buffer, LOD metric and palette size of `host_part` and its first cluster's flags unless
    `flags` is given; returns its triangle count."""
    host = mesh["parts"][part_index(mesh, host_part)]
    host_geometry = lod0_geometry(mesh, part_index(mesh, host_part))[0]
    node = Node(mesh["nodes"][node_index(mesh, carrier)])
    o, s = mesh["uv_compress"]
    low_uv, high_uv = o - 32767 * s, o + 32767 * s
    by_material = {}
    for p in pieces:
        by_material.setdefault(p["mat"], []).append(p)
    geometries = []
    tris = 0
    for path, group in by_material.items():
        pos = np.concatenate([p["pos"] for p in group])
        offsets = np.cumsum([0] + [len(p["pos"]) for p in group])
        idx = np.concatenate([p["idx"] + off for p, off in zip(group, offsets)])
        channels = {key: np.concatenate([p[short] for p in group]) for key, short in
                    (("normals", "n"), ("tangents", "t"), ("binormals", "b"))}
        for key in channels:
            v = channels[key] @ node.rot
            channels[key] = v / np.maximum(np.linalg.norm(v, axis=1, keepdims=True), 1e-9)
        uv = np.clip(np.concatenate([p["uv"] for p in group]), low_uv, high_uv)
        uv1 = np.clip(np.concatenate([p["uv1"] for p in group]), low_uv, high_uv)
        geometry = {"buffer": host_geometry["buffer"], "vertex_count": len(pos), "indices": idx.ravel().tolist(),
                    "positions": node.to_local(pos).ravel().tolist(), "uvs": uv.ravel().tolist(),
                    "uvs1": uv1.ravel().tolist(), "colours": np.concatenate([p["col"] for p in group]).ravel().tolist()}
        for key, v in channels.items():
            geometry[key] = v.ravel().tolist()
        cluster = {"material_index": material_index(mesh, path),
                   "flags": host["clusters"][0]["flags"] if flags is None else flags,
                   "palette": [-1] * len(host["clusters"][0]["palette"])}
        geometries.append((cluster, geometry))
        tris += len(idx)
    add_part(mesh, name + "_LOD0", node_index(mesh, carrier), geometries, host)
    return tris


def split_stock(mesh, pieces, variants):
    """Lift the matching FRAME_LOD0 islands into new parts on copies of FRAME's node.

    Each of `pieces` is {"cut": ..., "turn": (pivot, axis, degrees)}: "cut" is a list of (tris, xmin, ymin,
    zmin) signatures or a dict of IslandSet.select's arguments, "turn" (optional) the turn about the line through
    `pivot` along `axis` (model space) that the piece takes in a turned variant. `variants` is a list of
    (part name, turned): each new part holds all the pieces, turned if `turned`, else as retail has them.
    FRAME_LOD0 keeps everything else. Returns the triangle counts for a report.
    """
    islands = IslandSet(mesh)
    cuts = [islands.cut(p["cut"]) for p in pieces]
    masks = [np.logical_or.reduce([c[slot] for c in cuts]) for slot in range(len(islands.geoms))]
    frame = mesh["parts"][islands.part_i]
    turns = [(axis_rotation(p["turn"][1], p["turn"][2]), np.array(p["turn"][0], float)) if "turn" in p else None
             for p in pieces]

    lifted_parts = []
    for slot, geometry in enumerate(islands.geoms):
        cluster = frame["clusters"][geometry["cluster"]]
        tris = np.array(geometry["indices"]).reshape(-1, 3)
        owner = np.full(geometry["vertex_count"], -1)
        for piece, cut in enumerate(cuts):
            owner[tris[cut[slot]].ravel()] = piece
        lifted = subset(geometry, masks[slot])
        if lifted["vertex_count"]:
            lifted_parts.append((cluster, lifted, owner[np.unique(tris[masks[slot]])]))
        remaining = subset(geometry, ~masks[slot])
        geometry.clear()
        geometry.update(remaining)

    total = sum(len(m) for m in masks)
    lifted = int(sum(m.sum() for m in masks))
    for name, turned in variants:
        node = node_index(mesh, "FRAME")
        parts = [(cluster, turn(geometry, islands.node, turns if turned else [None] * len(turns), owner))
                 for cluster, geometry, owner in lifted_parts]
        add_part(mesh, name + "_LOD0", node, parts, frame)
    return {"frame_tris_before": total, "lifted_tris": lifted, "frame_tris_after": total - lifted}

def model_points(mesh, part_name, lod=0):
    """Model-space triangles (T,3,3) per cluster of a part at LOD0, with the cluster's material index."""
    i = part_index(mesh, part_name)
    node = node_of(mesh, mesh["parts"][i])
    out = []
    for g in mesh["lods"][lod]["geometry"]:
        if g["part"] != i or not g["indices"]:
            continue
        points = node.to_model(np.array(g["positions"]).reshape(-1, 3))
        tris = np.array(g["indices"]).reshape(-1, 3)
        out.append((mesh["parts"][i]["clusters"][g["cluster"]]["material_index"], points[tris]))
    return out


def grow_model_bounds(mesh, part_names):
    """Enlarge the model's box and sphere so they enclose the named LOD0 parts."""
    box = np.array(mesh["box"], float)
    sphere = np.array(mesh["sphere"], float)
    for name in part_names:
        for _, tris in model_points(mesh, name):
            pts = tris.reshape(-1, 3)
            box[:3] = np.minimum(box[:3], pts.min(0))
            box[3:] = np.maximum(box[3:], pts.max(0))
            sphere[3] = max(sphere[3], np.linalg.norm(pts - sphere[:3], axis=1).max())
    mesh["box"] = [float(v) for v in box]
    mesh["sphere"] = [float(v) for v in sphere]


def muzzle(mesh, reach=0.014, ring=0.0006):
    """The barrel's tip in model space, and FX_FIRE's offset from it: the centre of the vertices at the
    farthest +y point within `reach` of FX_FIRE's axis. The bore runs along +y through it."""
    fire = np.array(mesh["nodes"][node_index(mesh, "FX_FIRE")]["translation"], float)
    points = np.concatenate([tris.reshape(-1, 3) for p in mesh["parts"] if p["name"].endswith("_LOD0")
                             for _, tris in model_points(mesh, p["name"])])
    near = points[np.hypot(points[:, 0] - fire[0], points[:, 2] - fire[2]) < reach]
    tip = near[near[:, 1] > near[:, 1].max() - ring]
    centre = np.array([(tip[:, 0].min() + tip[:, 0].max()) / 2, near[:, 1].max(),
                       (tip[:, 2].min() + tip[:, 2].max()) / 2])
    return centre, fire - centre


def island_donor(mesh, signature, part_name="FRAME_LOD0"):
    """A donor for add_suppressor: the one island of `part_name` matching the (tris, xmin, ymin, zmin) `signature`,
    in model space (no node), its directions turned with the node, its rear face (lowest y) at y 0 and its axis not
    moved (add_suppressor centres it). Returns the model dict with the island as its one LOD0 geometry."""
    islands = IslandSet(mesh, part_name)
    masks = islands.pick([signature])
    slot = next(i for i, m in enumerate(masks) if m.any())
    geometry = subset(islands.geoms[slot], masks[slot])
    points = islands.node.to_model(np.array(geometry["positions"]).reshape(-1, 3))
    points[:, 1] -= points[:, 1].min()
    geometry["positions"] = points.ravel().tolist()
    for key in DIRECTIONS:
        geometry[key] = (np.array(geometry[key]).reshape(-1, 3) @ islands.node.rot.T).ravel().tolist()
    cluster = mesh["parts"][islands.part_i]["clusters"][geometry["cluster"]]
    geometry["part"], geometry["cluster"] = 0, 0
    return {"lods": [{"geometry": [geometry]}], "nodes": [],
            "parts": [{"placement_node": 0, "clusters": [cluster]}]}


def add_suppressor(mesh, donor, name, carrier, rear, length, diameter, material_index):
    """A copy of the donor model's one LOD0 geometry, scaled to `length` along +y and `diameter` across,
    its rear face at `rear` (model space) and centred on the axis there, as a new part riding `carrier`'s node.

    The donor's origin is its rear face and +y is forward. Returns the triangle count.
    """
    source = donor["lods"][0]["geometry"][0]
    donor_part = donor["parts"][source["part"]]
    donor_node = node_of(donor, donor_part)
    points = donor_node.to_model(np.array(source["positions"]).reshape(-1, 3))
    low, high = points.min(0), points.max(0)
    scale = np.array([diameter / (high[0] - low[0]), length / (high[1] - low[1]), diameter / (high[2] - low[2])])
    model = (points - [(low[0] + high[0]) / 2, low[1], (low[2] + high[2]) / 2]) * scale + rear
    count = source["vertex_count"]
    uv = np.array(source["uvs"]).reshape(count, 2)
    piece = {"pos": model, "uv": uv, "uv1": uv.copy(), "col": np.array(source["colours"]).reshape(count, 4),
             "idx": np.array(source["indices"]).reshape(-1, 3), "mat": mesh["materials"][material_index]}
    # Normals take the inverse scale, tangents and binormals the scale, all kept unit.
    for key, short, factor in (("normals", "n", 1 / scale), ("tangents", "t", scale), ("binormals", "b", scale)):
        vectors = (np.array(source[key]).reshape(-1, 3) @ donor_node.rot.T) * factor
        piece[short] = vectors / np.linalg.norm(vectors, axis=1, keepdims=True)
    return add_pieces(mesh, name, carrier, [piece], carrier + "_LOD0", donor_part["clusters"][0]["flags"])

