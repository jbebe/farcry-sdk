"""The laser pointer's model for Weapon Customization: Far Cry 3's silencer tube scaled to a small laser module with a
clamp bridging it to the handguard and a lens disc at its front, as the LASER part riding the carrier of the
handguard at that spot.

Everything is in model space, metres. The module's axis is parallel to the bore (+y); `lens` is the emitter, the
centre of the lens disc's front face, written to the archetype as WeaponCustomization.LaserX/Y/Z.
"""
import numpy as np

import sights as sg

LASER = "LASER"
LENGTH = 0.075
DIAMETER = 0.022
# The lens: a disc a little smaller than the tube's end, standing this far proud of it.
LENS_RADIUS = 0.0078
LENS_PROUD = 0.0012
LENS_SEGMENTS = 20
CLAMP_LENGTH = 0.011
CLAMP_HEIGHT = 0.026


def scaled(pieces, size, origin):
    """The donor's pieces with its box fitted to `size`, its rear-centre (x and z centred, y from the rear) at
    `origin`; normals take the inverse scale, tangents and binormals the scale, all kept unit."""
    import copy
    out = copy.deepcopy(pieces)
    points = np.concatenate([p["pos"] for p in out])
    lo, hi = points.min(0), points.max(0)
    scale = np.array(size, float) / (hi - lo)
    base = np.array([(lo[0] + hi[0]) / 2, lo[1], (lo[2] + hi[2]) / 2])
    for p in out:
        p["pos"] = (p["pos"] - base) * scale + origin
        for key, factor in (("n", 1 / scale), ("t", scale), ("b", scale)):
            v = p[key] * factor
            p[key] = v / np.maximum(np.linalg.norm(v, axis=1, keepdims=True), 1e-9)
        p["col"] = np.ones_like(p["col"])
    return out


def disc(x, y, z, radius, material, uv):
    """A disc facing +y, a fan from its centre."""
    angles = np.linspace(0, 2 * np.pi, LENS_SEGMENTS, endpoint=False)
    pos = np.vstack([[x, y, z]] + [[x + radius * np.cos(a), y, z + radius * np.sin(a)] for a in angles])
    count = len(pos)
    # Counter-clockwise seen from +y is (x, z) turning from +z to +x, so go from angle k to k-1.
    idx = np.array([(0, 1 + (k + 1) % LENS_SEGMENTS, 1 + k) for k in range(LENS_SEGMENTS)])
    first = np.cross(pos[idx[0, 1]] - pos[0], pos[idx[0, 2]] - pos[0])
    if first[1] < 0:
        idx = idx[:, ::-1]
    return {"pos": pos, "n": np.tile([0, 1.0, 0], (count, 1)), "t": np.tile([1.0, 0, 0], (count, 1)),
            "b": np.tile([0, 0, 1.0], (count, 1)), "uv": np.tile(uv, (count, 1)), "uv1": np.tile(uv, (count, 1)),
            "col": np.ones((count, 4)), "idx": idx, "mat": material}


def build_under(donor, material, x, y_front, z, top, length, diameter):
    """A pistol's laser: the tube with its front face at `y_front` and its axis through (x, z), slung under the frame
    whose underside is at `top` (a metre of z, above the axis) by two vertical straps, the rear one the guard's clamp.
    A lens disc at the front. Returns (pieces, lens)."""
    tube = sg.pieces_of(donor, "FRAME_LOD0")
    rear = y_front - length
    pieces = scaled(tube, (diameter, length, diameter), np.array([x, rear, z]))
    strap_height = top + 0.001 - z
    for y in (rear + 0.004, y_front - 0.004 - CLAMP_LENGTH):
        band = scaled(tube, (diameter * 0.8, CLAMP_LENGTH, strap_height), np.array([x, y, z + strap_height / 2]))
        pieces += band
    for p in pieces:
        p["mat"] = material
    radius = LENS_RADIUS * diameter / DIAMETER
    lens = np.array([x, y_front + LENS_PROUD, z])
    pieces.append(disc(x, y_front + LENS_PROUD, z, radius, sg.LASER_GLASS, sg.LASER_GLASS_UV))
    return pieces, lens


def build(donor, material, x, y_front, z, face_x, clamps=2):
    """The laser's pieces: the tube with its front face at `y_front` and its axis through (x, z), a lens disc, and
    `clamps` bands bridging from the axis to the handguard's left face at `face_x`. Returns (pieces, lens)."""
    tube = sg.pieces_of(donor, "FRAME_LOD0")
    rear = y_front - LENGTH
    pieces = scaled(tube, (DIAMETER, LENGTH, DIAMETER), np.array([x, rear, z]))
    for p in pieces:
        p["mat"] = material
    # A clamp spans from inside the handguard's face to the tube's axis: a flat band of the same tube.
    left, right = x - DIAMETER / 2 - 0.001, face_x + 0.004
    for k in range(clamps):
        y = rear + 0.008 + k * (LENGTH - 0.016 - CLAMP_LENGTH) / max(clamps - 1, 1)
        band = scaled(tube, (right - left, CLAMP_LENGTH, CLAMP_HEIGHT),
                      np.array([(left + right) / 2, y, z]))
        for p in band:
            p["mat"] = material
        pieces += band
    lens = np.array([x, y_front + LENS_PROUD, z])
    pieces.append(disc(x, y_front + LENS_PROUD, z, LENS_RADIUS, sg.LASER_GLASS, sg.LASER_GLASS_UV))
    return pieces, lens
