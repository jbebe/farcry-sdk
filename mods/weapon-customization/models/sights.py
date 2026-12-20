"""Sight parts for Weapon Customization: a holographic sight and the AR-16's scope on a rail, built from Far Cry 3's
reflex_a and the AS50's rail bars, the AR-16's rear sight and the user's M1903 iron sights, as new LOD0 parts that ride
FRAME's node.

A piece is a list of triangles in model space with the vertex channels of an .xbg geometry and a material game path;
`stock_model.add_pieces` turns pieces into a part of the host's mesh. Nothing here knows a gun: the configuration is in
build_layer.py's SIGHTS table.
"""
import copy
import json
import os

import numpy as np

import stock_model as sm

HOLO = "HOLO"
SCOPE_AR16 = "SCOPE_AR16"
# The M16A2's rear sight, metres: the flip leaf's metal round the large aperture, its thickness and the aperture's radius
# (5 mm across); the guard ears' rise above the handle's top and the base's; the span between the ears and their thickness;
# the windage drum's radius, ridges and hub radius, its thickness along x; the segments round the aperture.
REAR_SIGHT = "REAR_SIGHT"
FRONT_SIGHT = "FRONT_SIGHT"
LEAF_RING, LEAF_THICK, APERTURE_RADIUS = 0.002, 0.003, 0.0025
EAR_RISE, BASE_RISE = 0.012, 0.0025
EARS_APART, EAR_THICK = 0.014, 0.002
DRUM_RADIUS, DRUM_TEETH, HUB_RADIUS, DRUM_THICK = 0.0065, 20, 0.0025, 0.005
LEAF_SEGMENTS = 32
# The AR-16 scope's ocular lens in the M16's model space (centre, metres) and its radius.
M16_OCULAR = (0.0047, -0.0123, 0.1705)
OCULAR_RADIUS = 0.0121
# The reflex's glass: DRAGUNOV_LENS, alpha blended with no reflection cubemap, its texture (the scope lens's) sampled at
# one point where the coating is a faint amber (alpha 0.065). The scoped guns' *_LENS_EXT materials add a white
# reflection and a half-opaque grey, which read milky.
GLASS = "GRAPHICS\\_MATERIALS\\JLESAGE-M-2007072651549542.xbm"
GLASS_UV = (0.4902, 0.1387)
# The laser's lens disc: DART_RIFLE_EXT_LENS, a light blue tint, sampled at the texture's middle.
LASER_GLASS = "GRAPHICS\\_MATERIALS\\SDORE2-M-2008031144053153.xbm"
LASER_GLASS_UV = (0.5, 0.5)
# Picatinny slat pitch and the bar the AS50's rail is made of (y length, height); the rail is 21 mm wide.
PITCH = 0.0232
SLAT = 0.0116
SLAT_HEIGHT = 0.0053
BED = 0.003
RAIL_WIDTH = 0.021
SLATS = 5
RAIL_LENGTH = PITCH * (SLATS - 1) + SLAT
# The AS50's rail bar (tris, xmin, ymin, zmin) in its FRAME_LOD0.
AS50_BAR = (10, -0.0145, 0.0571, 0.1913)
# reflex_a: where its origin is on the rail (the clamp base's underside), its cluster -> material, its window.
REFLEX_REAR = 0.059


def _vec(values, stride, count):
    return np.array(values, float).reshape(count, stride)


def pieces_of(mesh, part_name, masks=None):
    """The part's LOD0 geometries as model-space pieces. `masks` (per cluster slot of FRAME's IslandSet) keeps
    only the masked triangles."""
    i = sm.part_index(mesh, part_name)
    node = sm.node_of(mesh, mesh["parts"][i])
    out = []
    for slot, g in enumerate(sm.part_geometry(mesh, i)):
        if masks is not None:
            g = sm.subset(g, masks[slot])
        if not g["indices"]:
            continue
        n = g["vertex_count"]
        piece = {"pos": node.to_model(_vec(g["positions"], 3, n)),
                 "uv": _vec(g["uvs"], 2, n), "col": _vec(g["colours"], 4, n),
                 "idx": np.array(g["indices"]).reshape(-1, 3),
                 "mat": sm.material_of(mesh, i, g)}
        for key, short in (("normals", "n"), ("tangents", "t"), ("binormals", "b")):
            piece[short] = _vec(g[key], 3, n) @ node.rot.T if key in g else np.tile([1.0, 0, 0], (n, 1))
        piece["uv1"] = _vec(g["uvs1"], 2, n) if "uvs1" in g else piece["uv"].copy()
        out.append(piece)
    return out


def moved(pieces, offset=(0, 0, 0)):
    out = copy.deepcopy(pieces)
    for p in out:
        p["pos"] = p["pos"] + np.array(offset, float)
    return out


def box(low, high, material, uv, colour=(1, 1, 1, 1)):
    """A closed box, a quad per face, every vertex at one texture point."""
    (x0, y0, z0), (x1, y1, z1) = low, high
    faces = [((1, 0, 0), (0, 1, 0), [(x1, y0, z0), (x1, y1, z0), (x1, y1, z1), (x1, y0, z1)]),
             ((-1, 0, 0), (0, 1, 0), [(x0, y1, z0), (x0, y0, z0), (x0, y0, z1), (x0, y1, z1)]),
             ((0, 1, 0), (1, 0, 0), [(x1, y1, z0), (x0, y1, z0), (x0, y1, z1), (x1, y1, z1)]),
             ((0, -1, 0), (1, 0, 0), [(x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1)]),
             ((0, 0, 1), (1, 0, 0), [(x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)]),
             ((0, 0, -1), (1, 0, 0), [(x0, y1, z0), (x1, y1, z0), (x1, y0, z0), (x0, y0, z0)])]
    pos, n, t, b, idx = [], [], [], [], []
    for normal, tangent, corners in faces:
        base = len(pos)
        pos += corners
        n += [normal] * 4
        t += [tangent] * 4
        b += [tuple(np.cross(normal, tangent))] * 4
        idx += [(base, base + 1, base + 2), (base, base + 2, base + 3)]
    count = len(pos)
    return {"pos": np.array(pos, float), "n": np.array(n, float), "t": np.array(t, float), "b": np.array(b, float),
            "uv": np.tile(uv, (count, 1)), "uv1": np.tile(uv, (count, 1)), "col": np.tile(colour, (count, 1)),
            "idx": np.array(idx), "mat": material}


def dot(pieces, material, uv):
    """One degenerate triangle at the centre of the pieces' box: a part the engine swaps the gun for but never draws."""
    points = np.concatenate([p["pos"] for p in pieces])
    centre = (points.min(0) + points.max(0)) / 2
    return {"pos": np.tile(centre, (3, 1)), "n": np.tile([0, 0, 1.0], (3, 1)), "t": np.tile([1.0, 0, 0], (3, 1)),
            "b": np.tile([0, 1.0, 0], (3, 1)), "uv": np.tile(uv, (3, 1)), "uv1": np.tile(uv, (3, 1)),
            "col": np.ones((3, 4)), "idx": np.array([[0, 1, 2]]), "mat": material}


def main_metal(mesh):
    """The host's FRAME material with the most triangles that is not a lens, and a texture point on it."""
    i = sm.part_index(mesh, "FRAME_LOD0")
    best = max(sm.part_geometry(mesh, i), key=lambda g: len(g["indices"]))
    return sm.material_of(mesh, i, best),_vec(best["uvs"], 2, best["vertex_count"]).mean(0)


def faces(polygons, material, uv):
    """Flat-shaded pieces: one per (corners, outward normal) polygon, fanned, wound to face its normal."""
    pos, n, t, b, idx = [], [], [], [], []
    for corners, normal in polygons:
        c = np.array(corners, float)
        normal = np.array(normal, float) / np.linalg.norm(normal)
        if np.cross(c[1] - c[0], c[2] - c[0]) @ normal < 0:
            c = c[::-1]
        tangent = c[1] - c[0]
        tangent = (tangent - normal * (tangent @ normal)) / np.linalg.norm(tangent - normal * (tangent @ normal))
        base = len(pos)
        pos += list(c)
        n += [normal] * len(c)
        t += [tangent] * len(c)
        b += [np.cross(normal, tangent)] * len(c)
        idx += [(base, base + k, base + k + 1) for k in range(1, len(c) - 1)]
    count = len(pos)
    return {"pos": np.array(pos), "n": np.array(n), "t": np.array(t), "b": np.array(b),
            "uv": np.tile(uv, (count, 1)), "uv1": np.tile(uv, (count, 1)), "col": np.ones((count, 4)),
            "idx": np.array(idx), "mat": material}


def prism_x(x0, x1, profile, metal, uv):
    """The convex polygon `profile` of (y, z) points, counter-clockwise with y right and z up, extruded along x."""
    polygons = [([(x1, y, z) for y, z in profile], (1, 0, 0)), ([(x0, y, z) for y, z in profile], (-1, 0, 0))]
    polygons += [([(x0, ya, za), (x1, ya, za), (x1, yb, zb), (x0, yb, zb)], (0, zb - za, ya - yb))
                 for (ya, za), (yb, zb) in zip(profile, profile[1:] + profile[:1])]
    return faces(polygons, metal, uv)


def peep_leaf(cx, y, z_low, z_hole, metal, uv):
    """The flip leaf: an upside-down U plate LEAF_THICK thick from y (its rear face) toward +y, its metal LEAF_RING wide
    round the aperture bored through it at (cx, z_hole)."""
    half, y1 = APERTURE_RADIUS + LEAF_RING, y + LEAF_THICK
    arch = [(half * np.cos(a), z_hole + half * np.sin(a)) for a in np.linspace(0, np.pi, LEAF_SEGMENTS // 2 + 1)]
    outline = [(cx + x, z) for x, z in [(-half, z_low), (half, z_low)] + arch]
    even = np.linspace(0, 2 * np.pi, LEAF_SEGMENTS, endpoint=False)
    angles = np.unique(np.round(np.concatenate([even, [np.arctan2(z - z_hole, x - cx) % (2 * np.pi)
                                                       for x, z in outline]]), 6))

    def boundary(a):
        """Where the ray from the aperture's centre at angle a leaves the outline."""
        d = np.array([np.cos(a), np.sin(a)])
        best = np.inf
        for p, q in zip(outline, outline[1:] + outline[:1]):
            e, s = np.array(q) - p, np.array(p) - (cx, z_hole)
            det = d[0] * -e[1] + d[1] * e[0]
            if abs(det) < 1e-12:
                continue
            t, u = (s[0] * -e[1] + s[1] * e[0]) / det, (d[0] * s[1] - d[1] * s[0]) / det
            if t > 0 and -1e-9 <= u <= 1 + 1e-9:
                best = min(best, t)
        return best * d + (cx, z_hole)

    inner = [(cx + APERTURE_RADIUS * np.cos(a), z_hole + APERTURE_RADIUS * np.sin(a)) for a in angles]
    outer = [tuple(boundary(a)) for a in angles]
    polygons = []
    for i in range(len(angles)):
        j = (i + 1) % len(angles)
        (ix, iz), (jx, jz), (ox, oz), (px, pz) = inner[i], inner[j], outer[i], outer[j]
        polygons += [([(ix, y, iz), (ox, y, oz), (px, y, pz), (jx, y, jz)], (0, -1, 0)),
                     ([(ix, y1, iz), (ox, y1, oz), (px, y1, pz), (jx, y1, jz)], (0, 1, 0)),
                     ([(ox, y, oz), (px, y, pz), (px, y1, pz), (ox, y1, oz)], (pz - oz, 0, ox - px)),
                     ([(ix, y, iz), (jx, y, jz), (jx, y1, jz), (ix, y1, iz)],
                      (cx - (ix + jx) / 2, 0, z_hole - (iz + jz) / 2))]
    return faces(polygons, metal, uv)


def knurled_drum(x0, x1, y, z, metal, uv):
    """The windage drum: a cylinder about the x axis from x0 to x1 centred (y, z), DRUM_RADIUS across, its rim cut into
    DRUM_TEETH ridges, a hub on its outer face."""
    def at(a, r, x):
        return (x, y + r * np.cos(a), z + r * np.sin(a))

    polygons = []
    knurl = [DRUM_RADIUS, DRUM_RADIUS - 0.0004] * DRUM_TEETH
    for radii, xa, xb in ((knurl, x0, x1), ([HUB_RADIUS] * 12, x1, x1 + 0.0004)):
        step = 2 * np.pi / len(radii)
        for k, ra in enumerate(radii):
            a, b, rb = k * step, (k + 1) * step, radii[(k + 1) % len(radii)]
            polygons += [([at(a, ra, xa), at(b, rb, xa), at(b, rb, xb), at(a, ra, xb)],
                          (0, np.cos(a + step / 2), np.sin(a + step / 2))),
                         ([(xb, y, z), at(a, ra, xb), at(b, rb, xb)], (1, 0, 0))]
    return faces(polygons, metal, uv)


def rear_sight(metal, uv, cx, y, handle_top, aperture, foot):
    """The M16A2's rear sight on the carry handle's flat top (z handle_top, 12.5 mm wide about x = cx): a base on the
    handle, the flip leaf with its aperture's centre at z `aperture`, the two guard ears either side of it from EAR_RISE
    above the handle down to the receiver's shoulders at z `foot`, and the windage drum on the right ear. `y` is the
    leaf's rear face."""
    top = handle_top + EAR_RISE
    inner, outer = EARS_APART / 2, EARS_APART / 2 + EAR_THICK
    base_top = handle_top + BASE_RISE
    pieces = [box((cx - inner, y - 0.0005, handle_top - 0.0005), (cx + inner, y + 0.0155, base_top), metal, uv)]
    # Each ear's flat top runs from behind the leaf to 4 mm past it, then slopes down to the base's top.
    ear = [(y - 0.0035, foot), (y + 0.0165, foot), (y + 0.0165, base_top), (y + 0.004, top + 0.001),
           (y - 0.0035, top + 0.001)]
    pieces += [prism_x(x0, x1, ear, metal, uv) for x0, x1 in ((cx - outer, cx - inner), (cx + inner, cx + outer))]
    pieces.append(peep_leaf(cx, y, base_top - 0.001, aperture, metal, uv))
    pieces.append(knurled_drum(cx + outer, cx + outer + DRUM_THICK, y + LEAF_THICK / 2, foot + DRUM_RADIUS + 0.001,
                               metal, uv))
    return pieces


# The M1903 rear leaf's plate spans these y (metres); its hole's rim lies within PEEP_REACH of the hole's centre, and
# the metal round a widened hole must stay at least PEEP_METAL thick.
PLATE_Y = (0.10735, 0.10905)
PEEP_REACH = 0.0014
PEEP_METAL = 0.0005


def widen_peep(pos, x, z, scale):
    """Scales the rear leaf's peep about its centre, in the leaf's plane, by `scale`: the vertices within PEEP_REACH of
    the nominal centre (`x`, `z`) on the plate's two faces, which are the hole's rim and bore wall (its normals
    radial, so they stay right). Stops when the metal left round the bigger hole would be under PEEP_METAL."""
    face = (pos[:, 1] > PLATE_Y[0]) & (pos[:, 1] < PLATE_Y[1])
    radius = np.hypot(pos[:, 0] - x, pos[:, 2] - z)
    rim = face & (radius < PEEP_REACH)
    centre = (pos[rim][:, [0, 2]].min(0) + pos[rim][:, [0, 2]].max(0)) / 2
    outer = np.hypot(pos[face & ~rim][:, 0] - centre[0], pos[face & ~rim][:, 2] - centre[1]).min()
    reach = np.hypot(pos[rim][:, 0] - centre[0], pos[rim][:, 2] - centre[1]).max() * scale
    if outer - reach < PEEP_METAL:
        raise SystemExit("the peep at scale %g leaves %.2f mm of metal" % (scale, (outer - reach) * 1000))
    pos[rim, 0] = centre[0] + (pos[rim, 0] - centre[0]) * scale
    pos[rim, 2] = centre[1] + (pos[rim, 2] - centre[1]) * scale


def user_irons(mesh, file, peep=None):
    """The user's M1903 iron sights from the JSON `file` made from their Blender scene (model space, metres; normals,
    two UV sets, indices in file winding): REAR_SIGHT the triangles behind y 0.5, FRONT_SIGHT those
    ahead of it, as pieces in the material the mesh holds under the JSON's name. `peep` is {"x", "z", "scale"}: the
    rear leaf's hole, near (x, z), made `scale` times as wide (widen_peep). Returns {part: pieces}."""
    with open(file) as handle:
        data = json.load(handle)
    material = next(m for m in mesh["materials"] if m.lower().endswith("\\" + data["material"].lower() + ".xbm"))
    pos, n = np.array(data["positions"]), np.array(data["normals"])
    if peep:
        widen_peep(pos, peep["x"], peep["z"], peep["scale"])
    uv, uv1, idx = np.array(data["uv"]), np.array(data["uv1"]), np.array(data["indices"])
    # Per-vertex tangent along +u and binormal along +v, from each triangle's edges, kept square to the normal.
    e1, e2 = pos[idx[:, 1]] - pos[idx[:, 0]], pos[idx[:, 2]] - pos[idx[:, 0]]
    d1, d2 = uv[idx[:, 1]] - uv[idx[:, 0]], uv[idx[:, 2]] - uv[idx[:, 0]]
    det = d1[:, :1] * d2[:, 1:] - d1[:, 1:] * d2[:, :1]
    det = np.where(np.abs(det) < 1e-12, 1e-12, det)
    t = np.zeros_like(pos)
    for corner in range(3):
        np.add.at(t, idx[:, corner], (e1 * d2[:, 1:] - e2 * d1[:, 1:]) / det)
    t -= n * np.einsum("ij,ij->i", t, n)[:, None]
    t /= np.maximum(np.linalg.norm(t, axis=1, keepdims=True), 1e-9)
    b = np.cross(n, t)
    rear = pos[idx].mean(1)[:, 1] < 0.5
    out = {}
    for part, rows in ((REAR_SIGHT, idx[rear]), (FRONT_SIGHT, idx[~rear])):
        used, local = np.unique(rows, return_inverse=True)
        out[part] = [{"pos": pos[used], "n": n[used], "t": t[used], "b": b[used], "uv": uv[used], "uv1": uv1[used],
                      "col": np.ones((len(used), 4)), "idx": local.reshape(-1, 3), "mat": material}]
    return out


def user_edit(mesh, file):
    """The user's edit of a stock geometry entry (`file`: the JSON made from their Blender scene, in user_irons'
    form plus the entry's "part" and "submesh"), same triangles as retail: every vertex they moved, and the normal of
    each whose normal they changed, is written into the entry in its node's space, its tangent and binormal squared to the
    new normal. Returns the number of vertices moved and the entry's part."""
    with open(file) as handle:
        data = json.load(handle)
    g = mesh["lods"][0]["geometry"][data["submesh"]]
    part_i = sm.part_index(mesh, data["part"])
    if g["part"] != part_i or sorted(map(sorted, np.array(g["indices"]).reshape(-1, 3).tolist())) != \
            sorted(map(sorted, data["indices"])):
        raise SystemExit("%s is not the stock geometry entry %d of %s" % (file, data["submesh"], data["part"]))
    node = sm.node_of(mesh, mesh["parts"][part_i])
    pos = np.array(g["positions"]).reshape(-1, 3)
    new_pos = node.to_local(np.array(data["positions"]))
    moved = np.linalg.norm(new_pos - pos, axis=1) > 1e-4
    pos[moved] = new_pos[moved]
    n, t, b = (np.array(g[k]).reshape(-1, 3) for k in ("normals", "tangents", "binormals"))
    new_n = np.array(data["normals"]) @ node.rot
    turned = np.linalg.norm(new_n - n, axis=1) > 0.05
    handed = np.sign(np.einsum("ij,ij->i", np.cross(n, t), b))
    n[turned] = new_n[turned]
    t[turned] -= n[turned] * np.einsum("ij,ij->i", t[turned], n[turned])[:, None]
    t[turned] /= np.maximum(np.linalg.norm(t[turned], axis=1, keepdims=True), 1e-9)
    b[turned] = np.cross(n[turned], t[turned]) * handed[turned, None]
    for key, values in (("positions", pos), ("normals", n), ("tangents", t), ("binormals", b)):
        g[key] = values.ravel().tolist()
    part = mesh["parts"][part_i]
    part["bounds"] = sm.bounds(np.concatenate([np.array(h["positions"]).reshape(-1, 3)
                                               for h in sm.part_geometry(mesh, part_i)]))
    return int(moved.sum()), data["part"]


def rail(bar, x, y0, z_bed, metal, uv, half_bed):
    """A base plate (half width `half_bed` about x), and five slats of the AS50's bars on it; `bar` is the bar's
    pieces in model space, any place. The slats' top is returned with the pieces."""
    pieces = [box((x - half_bed[0], y0, z_bed), (x + half_bed[1], y0 + RAIL_LENGTH, z_bed + BED), metal, uv)]
    source = bar[0]
    low, high = source["pos"].min(0), source["pos"].max(0)
    for k in range(SLATS):
        p = copy.deepcopy(source)
        p["pos"] = (p["pos"] - [(low[0] + high[0]) / 2, low[1], low[2]]) * \
            [RAIL_WIDTH / (high[0] - low[0]), SLAT / (high[1] - low[1]), SLAT_HEIGHT / (high[2] - low[2])] + \
            [x, y0 + k * PITCH, z_bed + BED]
        p["mat"], p["uv"], p["uv1"] = metal, np.tile(uv, (len(p["pos"]), 1)), np.tile(uv, (len(p["pos"]), 1))
        p["col"] = np.ones_like(p["col"])
        pieces.append(p)
    return pieces, z_bed + BED + SLAT_HEIGHT


def claws(x, y0, z_top, half, metal, uv):
    """Two jaws hugging the receiver's sides at each end of the rail."""
    out = []
    for y in (y0 + 0.002, y0 + RAIL_LENGTH - 0.016):
        for side in (-1, 1):
            a, b = x + side * half, x + side * (half + 0.003)
            out.append(box((min(a, b), y, z_top - 0.014), (max(a, b), y + 0.014, z_top), metal, uv))
    return out


def side_clamp(x_face, y0, z_top, metal, uv):
    """Two plates hanging 0.045 from the rail's ends down the receiver's side face at x_face, 0.003 outside it."""
    return [box((x_face, y, z_top - 0.045), (x_face + 0.003, y + 0.02, z_top), metal, uv)
            for y in (y0 + 0.006, y0 + RAIL_LENGTH - 0.026)]


def reflex(donor, reflex_material, glass_uv=GLASS_UV):
    """reflex_a's clusters as pieces, origin on the clamp base's underside: the body and the window frame in its
    own material, the glass in the lens material; the lens-edge cluster is left out."""
    pieces = pieces_of(donor, "FRAME_LOD0")
    out = []
    for p, cluster in zip(pieces, sm.part_geometry(donor, 0)):
        c = cluster["cluster"]
        if c == 3:
            continue
        p["col"] = np.ones_like(p["col"])
        p["mat"] = GLASS if c == 2 else reflex_material
        if c == 2:
            p["uv"] = np.tile(glass_uv, (len(p["pos"]), 1))
            p["uv1"] = p["uv"].copy()
        out.append(p)
    return out


def window(pieces):
    """The reflex's see-through opening: the hole of the window frame (cluster 1's ring), as the centre
    (x, y, z) and the half width and height. Glass is cluster 2, the frame the metal-material piece after it."""
    glass, frame = None, None
    for p in pieces:
        if p["mat"] == GLASS:
            glass = p
    # The window frame is the second metal piece: its hole is the largest empty rectangle about the glass centre.
    frame = [p for p in pieces if p["mat"] != GLASS][1]
    centre = glass["pos"].mean(0)
    tris = frame["pos"][frame["idx"]]
    res = 0.0001
    xs = np.arange(centre[0] - 0.02, centre[0] + 0.02, res)
    zs = np.arange(centre[2] - 0.02, centre[2] + 0.02, res)
    covered = np.zeros((len(zs), len(xs)), bool)
    for tri in tris:
        a = tri[:, [0, 2]]
        lo, hi = a.min(0), a.max(0)
        ix = np.arange(max(int((lo[0] - xs[0]) / res), 0), min(int((hi[0] - xs[0]) / res) + 2, len(xs)))
        iz = np.arange(max(int((lo[1] - zs[0]) / res), 0), min(int((hi[1] - zs[0]) / res) + 2, len(zs)))
        if not len(ix) or not len(iz):
            continue
        gx, gz = np.meshgrid(xs[ix], zs[iz])
        d = (a[1] - a[0], a[2] - a[0])
        det = d[0][0] * d[1][1] - d[0][1] * d[1][0]
        if abs(det) < 1e-14:
            continue
        u = ((gx - a[0][0]) * d[1][1] - (gz - a[0][1]) * d[1][0]) / det
        v = ((gz - a[0][1]) * d[0][0] - (gx - a[0][0]) * d[0][1]) / det
        covered[np.ix_(iz, ix)] |= (u >= 0) & (v >= 0) & (u + v <= 1)
    # Flood the empty cells from the glass centre.
    start = (int((centre[2] - zs[0]) / res), int((centre[0] - xs[0]) / res))
    seen = np.zeros_like(covered)
    stack = [start]
    while stack:
        r, c = stack.pop()
        if r < 0 or c < 0 or r >= covered.shape[0] or c >= covered.shape[1] or seen[r, c] or covered[r, c]:
            continue
        seen[r, c] = True
        stack += [(r + 1, c), (r - 1, c), (r, c + 1), (r, c - 1)]
    rows, cols = np.nonzero(seen)
    low = np.array([xs[cols.min()], zs[rows.min()]])
    high = np.array([xs[cols.max()], zs[rows.max()]])
    return np.array([(low[0] + high[0]) / 2, glass["pos"][:, 1].mean(), (low[1] + high[1]) / 2]), \
        (high[0] - low[0]) / 2, (high[1] - low[1]) / 2
