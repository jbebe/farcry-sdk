"""The strap and where the watch sits on Warren Clyde's left wrist, as the look study approved them:
Reuben's leather strap cut from his arm mesh with his own watch case removed, refitted around the
wrist, the faces under our case trimmed, and the watch lowered until the strap runs into the case.
Writes the strap's triangles in the arm's world frame and the watch's rigid placement there.

    blender -b --python strap.py -- <watch.fc2model> <warren.fc2model> <reuben.fc2model> <strap.json> [<clearance.json>]
"""
import json
import math
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "..", "tools", "BlenderFC2", "tests"))
# Importing it puts the add-on on the path and evicts an installed copy.
from _corpus import PACKAGE_ROOT  # noqa: F401

import bmesh
import bpy
import numpy as np
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree

from addon import import_xbg

WATCH, WARREN, REUBEN, TARGET, *CLEARANCE = sys.argv[sys.argv.index("--") + 1:]
# The watch's size, as a share of the stock one, and its station on the forearm in metres from the wrist.
SCALE = 0.5
STATION = 0.008 + 0.044 * SCALE
# The cluster of Warren's arm mesh holding his skin, and of Reuben's the watch glass and strap.
ARM_OBJECT, STRAP_OBJECT = 1, 13
# How far the strap's outer face is from the skin, as a share of the polar fit's thickness, and the
# clearance the fit leaves to the skin.
THICKNESS_SHARE, MARGIN = 0.4, 0.00045
# The strap's faces under the case are removed: those within this half width toward the pinky and
# depth toward the thumb, as arcs on a circle this much outside the arm's mean section radius.
CASE_HALF_WIDTH = 0.042 * SCALE
CASE_DEPTH = 0.055 * SCALE
CASE_CLEARANCE = 0.0056

# The strap's inner face is pushed out where clearance.py found it sinking into the skin of any arm in the
# constant poses: by the worst depth plus the first number, at most the second, spread this many
# 5 degree bins either side and faded out toward the case over this angle.
CLEARANCE_GAP, MAX_PUSH = 0.0, 0.0015
SPREAD_BINS, FADE = 4, math.radians(10)


def evaluated_mesh(obj):
    depsgraph = bpy.context.evaluated_depsgraph_get()
    mesh = bpy.data.meshes.new_from_object(obj.evaluated_get(depsgraph))
    mesh.transform(obj.matrix_world)
    return mesh


def circle_fit(x, y):
    system = np.c_[2 * x, 2 * y, np.ones(len(x))]
    solution = np.linalg.lstsq(system, x ** 2 + y ** 2, rcond=None)[0]
    return solution[0], solution[1]


def bins_fill(theta, values, count=72):
    """The smallest value in each angular bin, gaps interpolated around the circle and smoothed."""
    edges = np.linspace(-np.pi, np.pi, count + 1)
    index = np.clip(np.digitize(theta, edges) - 1, 0, count - 1)
    out = np.full(count, np.nan)
    for i in range(count):
        selected = index == i
        if selected.any():
            out[i] = values[selected].min()
    good = ~np.isnan(out)
    centres = (edges[:-1] + edges[1:]) / 2
    xs = np.r_[centres[good] - 2 * np.pi, centres[good], centres[good] + 2 * np.pi]
    ys = np.r_[out[good], out[good], out[good]]
    full = np.interp(centres, xs, ys)
    width = 3
    full = np.convolve(np.r_[full[-width:], full, full[:width]], np.ones(2 * width + 1) / (2 * width + 1), mode="valid")
    return centres, full


def empty_arcs(angles, polys, merge_deg=0.0):
    """The arcs round the axis no face covers, as (centre, width) in degrees, widest first; arcs
    separated by less than merge_deg of coverage count as one."""
    covered = np.zeros(3600, bool)
    for p in polys:
        a = np.sort(angles[list(p)])
        lo, hi = (a[0], a[-1]) if a[-1] - a[0] < np.pi else (a[a > 0].min(), a[a <= 0].max() + 2 * np.pi)
        for k in range(int((lo + np.pi) * 572.96), int((hi + np.pi) * 572.96) + 1):
            covered[k % 3600] = True
    if covered.all():
        return []
    for _ in range(2):
        # Close the covered stretches shorter than merge_deg lying between empty ones.
        k0 = int(np.argmin(covered))
        rolled = np.roll(covered, -k0)
        runs, start = [], None
        for k in range(3600):
            if rolled[k] and start is None:
                start = k
            if (not rolled[k] or k == 3599) and start is not None:
                runs.append((start, k if not rolled[k] else 3600))
                start = None
        for lo, hi in runs:
            if hi - lo < merge_deg * 10 and lo > 0 and hi < 3600:
                rolled[lo:hi] = False
        covered = np.roll(rolled, k0)
    k0 = int(np.argmax(covered))
    rolled = np.roll(~covered, -k0)
    arcs, start = [], None
    for k in range(3600):
        if rolled[k] and start is None:
            start = k
        if (not rolled[k] or k == 3599) and start is not None:
            end = k if not rolled[k] else 3600
            # Index i is the angle i / 10 - 180 degrees.
            centre = ((start + end) / 2 + k0) / 10 - 180
            arcs.append(((centre + 180) % 360 - 180, (end - start) / 10))
            start = None
    return sorted(arcs, key=lambda r: -r[1])


def report_arcs(stage, angles, polys, merge_deg=0.0):
    for centre, width in empty_arcs(angles, polys, merge_deg)[:5]:
        print("strap: %s: empty arc %.0f deg wide, centred %+.0f deg" % (stage, width, centre))


def refit(points, polys, frame):
    """The ring's points wound onto the arm's surface: each keeps its angle and its place along the
    arm, and sits at the skin's radius there plus the ring's own thickness. The ring is rotated
    so its axis is the arm's, and has no case; the gap where Reuben's case was is turned to the
    back of the wrist, under ours."""
    n, t, d, centre, bvh = frame["n"], frame["t"], frame["d"], frame["centre"], frame["bvh"]
    across_n, across_t, along = points @ n, points @ t, points @ d
    cx, cy = circle_fit(across_n, across_t)
    x, y = across_n - cx, across_t - cy
    theta, radius = np.arctan2(y, x), np.hypot(x, y)
    centres, ring = bins_fill(theta, radius)
    shift = -math.radians(empty_arcs(theta, polys, 15.0)[0][0])
    theta = (theta + shift + np.pi) % (2 * np.pi) - np.pi
    centres, ring = bins_fill(theta, radius)
    ring_at = np.interp(theta, np.r_[centres - 2 * np.pi, centres, centres + 2 * np.pi], np.r_[ring, ring, ring])
    skin = np.zeros(len(points))
    for i in range(len(points)):
        direction = Vector(math.cos(theta[i]) * n + math.sin(theta[i]) * t)
        origin = Vector(centre) + Vector(d) * float(along[i] - along.mean())
        hit = bvh.ray_cast(origin, direction, 0.3)
        skin[i] = (Vector(hit[0]) - origin).length if hit[0] is not None else np.nan
    skin = np.where(np.isnan(skin), np.nanmean(skin), skin)
    outer = skin + MARGIN + np.maximum(0.0, radius - ring_at) * THICKNESS_SHARE
    fitted = (np.array(centre)[None, :] + np.outer(along - along.mean(), d)
              + np.outer(np.cos(theta) * outer, n) + np.outer(np.sin(theta) * outer, t))
    return fitted, theta, float(np.percentile(outer - skin, 95)), float(skin.mean())


watch = import_xbg.load(WATCH, lod=0)
warren = import_xbg.load(WARREN, lod=0)
reuben = import_xbg.load(REUBEN, lod=0)
for obj in reuben["parts"] + [reuben["armature"]]:
    obj.hide_viewport = True
bpy.context.view_layer.update()

# The arm's axes: along the forearm to the wrist, out of the back of the hand, and across it.
armature = warren["armature"]
elbow = armature.matrix_world @ armature.data.bones["L Forearm"].head_local
wrist = armature.matrix_world @ armature.data.bones["L Hand"].head_local
along_arm = (wrist - elbow).normalized()
back = Vector((0, -1, 0))
normal = (back - along_arm * back.dot(along_arm)).normalized()
across = along_arm.cross(normal)
thumb_to_pinky = (armature.matrix_world @ armature.data.bones["L Pinky01"].head_local
                  - armature.matrix_world @ armature.data.bones["L Thumb01"].head_local)
pinky_side = across if thumb_to_pinky.dot(across) > 0 else -across

arm_mesh = evaluated_mesh(warren["parts"][ARM_OBJECT])
arm_points = np.array([v.co[:] for v in arm_mesh.vertices])
arm_bvh = BVHTree.FromPolygons([v.co[:] for v in arm_mesh.vertices], [p.vertices[:] for p in arm_mesh.polygons])

# The arm's section at the watch's station, its middle on the back normal and across.
station_point = wrist - along_arm * STATION
relative = arm_points - np.array(station_point)
lengthwise = relative @ np.array(along_arm)
for half in (0.005, 0.008, 0.012, 0.02, 0.03):
    near = (np.abs(lengthwise) < half) & (np.linalg.norm(relative, axis=1) < 0.12)
    if near.sum() >= 16:
        break
section = relative[near]
plane = np.stack([section @ np.array(normal), section @ np.array(across)], 1)
middle = (plane.max(0) + plane.min(0)) / 2
frame = dict(n=np.array(normal), t=np.array(across), d=np.array(along_arm),
             centre=np.array(station_point + normal * middle[0] + across * middle[1]), bvh=arm_bvh)

# Reuben's strap: the watch glass and strap cluster of his arm without the faces that make his case.
ring = evaluated_mesh(reuben["parts"][STRAP_OBJECT])
maker = bmesh.new()
maker.from_mesh(ring)
uv_layer = maker.loops.layers.uv.verify()
case = [f for f in maker.faces
        if sum(l[uv_layer].uv[0] for l in f.loops) / len(f.loops) > 0.5
        and sum(l[uv_layer].uv[1] for l in f.loops) / len(f.loops) < 0.5]
whole_points = np.array([v.co[:] for v in ring.vertices])
whole_polys = [p.vertices[:] for p in ring.polygons]
bmesh.ops.delete(maker, geom=case, context="FACES")
bmesh.ops.delete(maker, geom=[v for v in maker.verts if not v.link_faces], context="VERTS")
maker.to_mesh(ring)
maker.free()
polys = [p.vertices[:] for p in ring.polygons]

points = np.array([v.co[:] for v in ring.vertices])
centroid = points.mean(0)
axis = np.linalg.svd(points - centroid)[2][2]
if axis @ np.array(along_arm) < 0:
    axis = -axis
tilt = np.cross(axis, np.array(along_arm))
sine, cosine = np.linalg.norm(tilt), axis @ np.array(along_arm)
cross_matrix = np.array([[0, -tilt[2], tilt[1]], [tilt[2], 0, -tilt[0]], [-tilt[1], tilt[0], 0]])
turn = np.eye(3) + cross_matrix + cross_matrix @ cross_matrix * ((1 - cosine) / sine ** 2) if sine > 1e-9 else np.eye(3)
turned = (points - centroid) @ turn.T
# Where the openings are in Reuben's ring as cut, before the refit: with his case, without it.
cx, cy = circle_fit(turned @ frame["n"], turned @ frame["t"])
for stage, cloud, faces in (("source", (whole_points - centroid) @ turn.T, whole_polys), ("case removed", turned, polys)):
    report_arcs(stage, np.arctan2(cloud @ frame["t"] - cy, cloud @ frame["n"] - cx), faces)
fitted, theta, thickness, skin_radius = refit(turned, polys, frame)

# The faces under the case are dropped: those wholly within its width and depth, round the pinky side.
sign = 1.0 if float(np.dot(np.array(pinky_side), frame["t"])) > 0 else -1.0
semi_axes = (plane.max(0) - plane.min(0)) / 2
outer_radius = float(semi_axes.mean()) + CASE_CLEARANCE
for vertex, place in zip(ring.vertices, fitted):
    vertex.co = Vector(place)
angle_plus, angle_minus = CASE_HALF_WIDTH / outer_radius, -CASE_DEPTH / outer_radius
signed = sign * theta
maker = bmesh.new()
maker.from_mesh(ring)
maker.verts.index_update()
under = [f for f in maker.faces if all(angle_minus < signed[v.index] < angle_plus for v in f.verts)]
bmesh.ops.delete(maker, geom=under, context="FACES")
bmesh.ops.delete(maker, geom=[v for v in maker.verts if not v.link_faces], context="VERTS")
maker.to_mesh(ring)
maker.free()

# The ring's inner face pushed out to clear every posed arm, the outer face with it so the strap keeps
# its thickness. The push is a function of the angle round the arm alone.
pushed = 0.0
if CLEARANCE:
    depths = json.load(open(CLEARANCE[0]))["arms"]
    worst = np.max([a["vertex_depth_m"] for a in depths.values()], axis=0)
    measured = np.array(json.load(open(CLEARANCE[0]))["strap_angles_rad"])
    if len(worst) != len(measured):
        raise ValueError("clearance.json holds no angles for its depths")
    places = np.array([v.co[:] for v in ring.vertices]) - np.array(frame["centre"])
    angle = np.arctan2(places @ frame["t"], places @ frame["n"])
    bins = 72
    # The depths were measured on a strap of other vertices; they carry over by their angle round the arm.
    where = np.minimum(((measured + np.pi) / (2 * np.pi) * bins).astype(int), bins - 1)
    need = np.zeros(bins)
    for b, w in zip(where, np.clip(worst + CLEARANCE_GAP, 0.0, MAX_PUSH)):
        need[b] = max(need[b], w)
    reach = np.arange(-SPREAD_BINS, SPREAD_BINS + 1)
    wide = np.max([np.roll(need, k) for k in reach], axis=0)
    kernel = 0.5 * (1 + np.cos(np.pi * np.arange(-SPREAD_BINS + 1, SPREAD_BINS) / SPREAD_BINS))
    soft = sum(w * np.roll(wide, -k) for k, w in zip(range(-SPREAD_BINS + 1, SPREAD_BINS), kernel)) / kernel.sum()
    centres = (np.arange(bins) + 0.5) * 2 * np.pi / bins - np.pi
    push = np.interp(angle, np.r_[centres - 2 * np.pi, centres, centres + 2 * np.pi], np.r_[soft, soft, soft])
    gap_edge = np.maximum(np.maximum(angle_minus - sign * angle, sign * angle - angle_plus), 0.0)
    fade = np.clip(gap_edge / FADE, 0.0, 1.0)
    push *= fade * fade * (3 - 2 * fade)
    direction = np.outer(np.cos(angle), frame["n"]) + np.outer(np.sin(angle), frame["t"])
    for vertex, shift, way in zip(ring.vertices, push, direction):
        vertex.co = vertex.co + Vector(way * shift)
    pushed = float(push.max())

places = np.array([v.co[:] for v in ring.vertices]) - np.array(frame["centre"])
report_arcs("final", np.arctan2(places @ frame["t"], places @ frame["n"]), [p.vertices[:] for p in ring.polygons])

# The watch's place: its dial to the back of the wrist, 12 o'clock toward the pinky, sunk until the
# strap runs into the case.
hit = arm_bvh.ray_cast(Vector(frame["centre"]) + normal * 0.15, -normal, 0.3)
skin_point = Vector(hit[0])
y_axis = -normal
x_axis = y_axis.cross(pinky_side)
placement = Matrix((x_axis, y_axis, pinky_side)).transposed().to_4x4()
bpy.context.view_layer.update()
frame_points = [o.matrix_world @ p.co for o in watch["parts"] if o.name.startswith("FRAME_LOD0")
                for p in o.data.vertices]
frame_heights = [p.y for p in frame_points if p.z < -0.055]
sunk = 0.5 * (min(frame_heights) + max(frame_heights))
position = skin_point + normal * (sunk * SCALE + thickness)
placement.translation = position

ring.calc_loop_triangles()
uv = ring.uv_layers[0].data
uv1 = ring.uv_layers[1].data if len(ring.uv_layers) > 1 else None
colour = ring.color_attributes.get("Colour")
vertex_uv, vertex_uv1 = {}, {}
for loop in ring.loops:
    vertex_uv.setdefault(loop.vertex_index, list(uv[loop.index].uv))
    if uv1:
        vertex_uv1.setdefault(loop.vertex_index, list(uv1[loop.index].uv))
count = len(ring.vertices)
result = {
    "positions": [list(v.co) for v in ring.vertices],
    "uvs": [vertex_uv[i] for i in range(count)],
    "uvs1": [vertex_uv1[i] for i in range(count)] if uv1 else None,
    "colours": [list(colour.data[i].color) for i in range(count)] if colour else None,
    "triangles": [list(t.vertices) for t in ring.loop_triangles],
    "placement": [list(row) for row in placement],
    "scale": SCALE,
    "log": {"station_m": STATION, "pos": [round(c, 4) for c in position], "gap_m": thickness,
            "mean_arm_r": skin_radius, "stub_height_local_y_m": sunk, "vertices": count,
            "triangles": len(ring.loop_triangles)},
}
with open(TARGET, "w") as handle:
    json.dump(result, handle)
print("strap: %d vertices, %d triangles, watch at %s, pushed up to %.1f mm" % (
    count, len(ring.loop_triangles), result["log"]["pos"], pushed * 1000))
