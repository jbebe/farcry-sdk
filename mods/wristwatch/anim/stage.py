"""The scene every script here works in: Warren Clyde's first-person arms, the stock watch hung off
the left hand and posed by a stock bank, the worn watch on the forearm at the mount, and the eye.

Run under Blender, with the add-on's own files.
"""
import json
import math
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, os.path.join(REPO, "tools", "BlenderFC2", "tests"))
# Importing it puts the add-on on the path and evicts an installed copy.
from _corpus import PACKAGE_ROOT  # noqa: F401, E402

import bpy  # noqa: E402
import numpy as np  # noqa: E402
from bpy_extras.object_utils import world_to_camera_view  # noqa: E402
from mathutils import Matrix, Quaternion, Vector  # noqa: E402
from mathutils.bvhtree import BVHTree  # noqa: E402

from addon import convert, import_mab, import_xbg, sight  # noqa: E402
from addon.import_mab import FIRST_FRAME, clip_for, timing  # noqa: E402

# The banks the watch has, each by what it does to the arms, the mount the worn watch sits at and the
# game folder the banks are in.
BANKS = {
    "draw_+000fw_watch_i1": "raise", "draw_+000fw_watchbedroll_i1": "raise", "holster_+000fw_watch_i1": "lower",
    "idle_+000fw_watch_i1": "breathe", "rotate_+000fw_watchbedroll_i1": "hold",
    "transitionccw_+000fw_watch_i1": "hold", "transitioncw_+000fw_watch_i1": "hold",
    "agree_+000fw_watchbedroll_i1": "carry",
}
MOUNT = os.path.join(HERE, "..", "model", "mount.json")
FOLDER = "graphics/characters/_common/animations/equipment/equipped_gadget/watch/"
TWIST = "L D Forearm twist U"
FINGERS = ["%s0%d" % (finger, joint) for finger in ("Index", "Middle", "Ring", "Pinky", "Thumb") for joint in (1, 2, 3)]
ARM = ["Clavicle", "UpperArm", "Forearm", "Hand"]
SIDE_PARTS = ("Forearm", "Hand", "Index", "Middle", "Ring", "Pinky", "Thumb")
CASE_PARTS = ("FRAME_LOD0", "RING_LOD0")
RIGHT_FINGER_BONES = ["R %s0%d" % (digit, joint) for digit in ("Thumb", "Index") for joint in (1, 2, 3)]


def rigid(m):
    location, rotation, _scale = m.decompose()
    return Matrix.LocRotScale(location, rotation, None)


def node(obj, name):
    return obj.matrix_world @ convert.node_frame(obj.pose.bones[name].matrix)


def rotvec_to_matrix(v):
    angle = float(np.linalg.norm(v))
    if angle < 1e-12:
        return Matrix.Identity(3)
    return Matrix.Rotation(angle, 3, Vector(v / angle))


def matrix_to_rotvec(m):
    q = m.to_quaternion()
    angle = q.angle
    if angle > math.pi:
        angle -= 2 * math.pi
    return np.array(q.axis) * angle


def lm(fun, x0, lo=None, hi=None, iters=60):
    """Levenberg-Marquardt on a residual vector, with the finite-difference Jacobian."""
    x = np.array(x0, float)
    lam = 1e-2
    f = fun(x)
    cost = f @ f
    for _ in range(iters):
        jac = np.zeros((len(f), len(x)))
        for i in range(len(x)):
            dx = np.zeros(len(x))
            dx[i] = 1e-5
            jac[:, i] = (fun(x + dx) - f) / 1e-5
        try:
            step = -np.linalg.solve(jac.T @ jac + lam * np.eye(len(x)), jac.T @ f)
        except np.linalg.LinAlgError:
            break
        trial = x + step
        if lo is not None:
            trial = np.clip(trial, lo, hi)
        ft = fun(trial)
        ct = ft @ ft
        if ct < cost:
            x, f, cost = trial, ft, ct
            lam = max(lam * 0.4, 1e-9)
            if np.linalg.norm(step) < 1e-7:
                break
        else:
            lam *= 5
            if lam > 1e8:
                break
    return x, cost


def smooth(x):
    x = min(1.0, max(0.0, x))
    return x * x * (3 - 2 * x)


def gaussian(rows, sigma, loop=False):
    """Each column of `rows` (frames by values) smoothed over time, the ends held, or wrapped round for a
    loop whose last frame is its first."""
    rows = np.asarray(rows, float)
    if sigma <= 0 or len(rows) < 3:
        return rows
    reach = int(math.ceil(3 * sigma))
    kernel = np.exp(-0.5 * (np.arange(-reach, reach + 1) / sigma) ** 2)
    kernel /= kernel.sum()
    if loop:
        cycle = rows[:-1]
        padded = np.concatenate([cycle[-reach:], rows, cycle[1:reach + 1]])
    else:
        padded = np.concatenate([np.repeat(rows[:1], reach, 0), rows, np.repeat(rows[-1:], reach, 0)])
    return np.stack([np.convolve(padded[:, i], kernel, mode="valid") for i in range(rows.shape[1])], axis=1)


def close_loop(rows):
    """`rows` (frames by values) with the drift from the first frame to the last taken out linearly, so the
    last frame is the first."""
    rows = np.asarray(rows, float)
    ramp = np.linspace(0.0, 1.0, len(rows))[:, None]
    return rows - ramp * (rows[-1] - rows[0])


def hold_ease(g, f, count, loop, hold, ease):
    """How much of frame f's hold-back frame g keeps: all within `hold` frames, then eased out over `ease`
    more (round the wrap for a loop)."""
    apart = abs(g - f)
    if loop:
        apart = min(apart, count - 1 - apart)
    return smooth(1.0 - (apart - hold) / (ease + 1.0))


def side_of(group):
    if group and any(part in group for part in SIDE_PARTS) and group[:2] in ("L ", "R "):
        return group[0]
    return None


# A vertex's dominant group: the left hand with its fingers, the left forearm, the right side, and the right
# thumb and index.
PIECES = {"left hand": lambda g: g.startswith("L ") and (g == "L Hand" or g[2:] in FINGERS),
          "left forearm": lambda g: g.startswith("L ") and "Forearm" in g,
          "right": lambda g: side_of(g) == "R", "right digits": lambda g: g in RIGHT_FINGER_BONES}


class Stage:
    def __init__(self, avatar, stock, worn, mount, bank_folder):
        bpy.ops.wm.read_factory_settings(use_empty=True)
        self.scene = bpy.context.scene
        self.mount = Matrix(json.load(open(mount))["bones"][TWIST]["mount"])
        self.dial = Vector(json.load(open(mount))["bones"][TWIST]["self_check"]["dial_centre_in_watch"])
        self.av = import_xbg.load(avatar, lod=0)
        self.arm = self.av["armature"]
        self.pack = self.av["pack"]
        self.stock = import_xbg.load(stock, lod=0, with_textures=False)
        self.held = self.stock["armature"]
        # The stock pack's own body is not Warren's: its banks pose Warren's instead.
        for obj in list(self.stock["actor"]["collection"].objects):
            bpy.data.objects.remove(obj, do_unlink=True)
        self.worn = import_xbg.load(worn, lod=0)
        self.watch = self.worn["armature"]
        for part in self.worn["parts"]:
            for material in part.data.materials:
                if material is not None and hasattr(material, "surface_render_method"):
                    material.surface_render_method = "DITHERED"
        self.folder = bank_folder
        self.eye = sight._eye_camera(self.arm)
        self.heads = sight._head_parts(self.arm)
        self.rest = {b.name: b.matrix_local.copy() for b in self.arm.data.bones}
        self.bones = self.arm.data.bones
        self.twist_parent = self.arm.data.bones[TWIST].parent.name
        self.case_stock = self._case(self.held, [p for p in self.stock["parts"]])
        self.case_worn = self._case(self.watch, self.worn["parts"])
        self.whole_worn = self._case(self.watch, self.worn["parts"], None)
        self._digit_groups()
        bpy.context.view_layer.update()

    def bank(self, name):
        return self.folder + "1stge_uppb_" + name + ".mab"

    def _case(self, armature, parts, names=CASE_PARTS):
        """The bezel and ring (or the parts named, or every part) as a BVH and a mesh in the watch's own
        frame, with the Frame bone's rest."""
        depsgraph = bpy.context.evaluated_depsgraph_get()
        points, faces = [], []
        for obj in parts:
            if names and not obj.name.startswith(names):
                continue
            ev = obj.evaluated_get(depsgraph)
            mesh = ev.to_mesh()
            mesh.calc_loop_triangles()
            base = len(points)
            to_arm = armature.matrix_world.inverted() @ ev.matrix_world
            points += [tuple(to_arm @ v.co) for v in mesh.vertices]
            faces += [tuple(i + base for i in t.vertices) for t in mesh.loop_triangles]
            ev.to_mesh_clear()
        frame = armature.data.bones["Frame"].matrix_local.copy()
        return {"bvh": BVHTree.FromPolygons(points, faces), "frame_rest": frame,
                "points": np.array(points), "faces": faces, "armature": armature}

    def _digit_groups(self):
        """For each arm part, each vertex's dominant group and its side, so a pose's mesh can be cut by hand."""
        self.arm_parts = []
        for obj in self.av["parts"]:
            if obj in self.heads:
                continue
            names = [g.name for g in obj.vertex_groups]
            dominant = []
            for v in obj.data.vertices:
                best, weight = None, 0.0
                for g in v.groups:
                    if g.weight > weight:
                        best, weight = names[g.group], g.weight
                dominant.append(best)
            sides = [side_of(g) for g in dominant]
            if any(sides):
                self.arm_parts.append((obj, dominant, sides))

    def case_frame(self, case):
        """The watch case's frame in the world now: the Frame bone's pose over its rest."""
        arm = case["armature"]
        return arm.matrix_world @ arm.pose.bones["Frame"].matrix @ case["frame_rest"].inverted()

    def arm_points(self, pieces=None):
        """Evaluated arm vertices in the world: {group: [Vector]}, and per piece the triangles wholly in it as
        a BVH and its vertices. A piece is a label and a test on a vertex's dominant group; by default the
        two sides' forearms, hands and fingers."""
        pieces = pieces or {"L": lambda g: side_of(g) == "L", "R": lambda g: side_of(g) == "R"}
        depsgraph = bpy.context.evaluated_depsgraph_get()
        groups = {}
        cut = {label: ([], []) for label in pieces}
        for obj, dominant, side in self.arm_parts:
            ev = obj.evaluated_get(depsgraph)
            mesh = ev.to_mesh()
            mesh.calc_loop_triangles()
            world = [ev.matrix_world @ v.co for v in mesh.vertices]
            member = {label: [bool(g) and test(g) for g in dominant] for label, test in pieces.items()}
            index = {label: {} for label in pieces}
            for i, s in enumerate(side):
                if s:
                    groups.setdefault(dominant[i], []).append(world[i])
                for label in pieces:
                    if member[label][i]:
                        index[label][i] = len(cut[label][0])
                        cut[label][0].append(world[i])
            for t in mesh.loop_triangles:
                a, b, c = t.vertices
                for label in pieces:
                    m = member[label]
                    if m[a] and m[b] and m[c]:
                        cut[label][1].append((index[label][a], index[label][b], index[label][c]))
            ev.to_mesh_clear()
        trees = {label: BVHTree.FromPolygons([tuple(v) for v in verts], tris) if tris else None
                 for label, (verts, tris) in cut.items()}
        return groups, trees, {label: v[0] for label, v in cut.items()}

    def record(self):
        """Every pose bone's basis as it is now, evaluated."""
        ev = self.arm.evaluated_get(bpy.context.evaluated_depsgraph_get())
        return {pb.name: (pb.location.copy(), pb.rotation_quaternion.copy()) for pb in ev.pose.bones}

    def apply(self, rec, over):
        """Pose the arm as `rec` (every bone's basis) with `over` ({bone: quaternion}) on top."""
        for name, (location, rotation) in rec.items():
            pb = self.arm.pose.bones[name]
            pb.location = location
            pb.rotation_quaternion = rotation
        for name, q in over.items():
            self.arm.pose.bones[name].rotation_quaternion = q
        bpy.context.view_layer.update()

    def measure_arm(self, digits):
        """The left hand's and forearm's triangle overlaps with the right side, each digit's tip gap to the
        worn case in millimetres, the right thumb and index's cuts into the worn watch, and the pieces'
        trees and vertices."""
        groups, trees, verts = self.arm_points(PIECES)
        frame = self.case_frame(self.case_worn)
        overlaps = {p: cuts(trees[p], trees["right"]) for p in ("left hand", "left forearm")}
        gaps = {d: 1000 * gap(frame, self.case_worn, groups["R %s03" % d])[0] for d in digits}
        return overlaps, gaps, cuts(trees["right digits"], placed(frame, self.whole_worn)), trees, verts

    def frame(self, f):
        self.scene.frame_set(f + FIRST_FRAME)
        bpy.context.view_layer.update()

    def stock_bank(self, name):
        """Pose Warren and the held watch with a stock bank; its last frame."""
        path = self.bank(name)
        loaded = import_mab.load(self.stock["pack"], path, self.held, actor={"armature": self.arm})
        last = timing(clip_for(loaded["bank"], self.stock["pack"].rig(actor=True)))[0]
        return last

    def light(self, width=960, height=540):
        scene = self.scene
        scene.render.resolution_x, scene.render.resolution_y = width, height
        scene.render.resolution_percentage = 100
        for engine in ("BLENDER_EEVEE", "BLENDER_EEVEE_NEXT", "CYCLES"):
            try:
                scene.render.engine = engine
                break
            except TypeError:
                continue
        try:
            scene.eevee.taa_render_samples = 24
        except AttributeError:
            pass
        scene.view_settings.view_transform = "Standard"
        world = bpy.data.worlds.new("w")
        world.use_nodes = True
        background = world.node_tree.nodes["Background"]
        background.inputs[0].default_value = (0.42, 0.44, 0.47, 1)
        background.inputs[1].default_value = 1.0
        scene.world = world
        for name, energy, angles in (("sun", 3.5, (50, 0, 30)), ("fill", 1.2, (70, 0, -140))):
            data = bpy.data.lights.new(name, "SUN")
            data.energy = energy
            obj = bpy.data.objects.new(name, data)
            obj.rotation_euler = [math.radians(a) for a in angles]
            scene.collection.objects.link(obj)
        for obj in self.heads:
            obj.hide_render = True
            obj.hide_viewport = True
        scene.camera = self.eye

    def hide_stock_watch(self, hidden=True):
        for obj in [self.held] + list(self.stock["parts"]):
            obj.hide_render = hidden

    def place_worn(self):
        """The worn watch at the mount on the forearm's twist bone, as the arm is posed now."""
        self.watch.matrix_world = node(self.arm, TWIST) @ self.mount
        bpy.context.view_layer.update()

    def render(self, path, camera=None):
        self.scene.camera = camera or self.eye
        self.scene.render.filepath = path
        bpy.ops.render.render(write_still=True)

    def world_point(self, name, which="head"):
        bone = self.arm.pose.bones[name]
        return self.arm.matrix_world @ (bone.head if which == "head" else bone.tail)

    def view(self, point):
        co = world_to_camera_view(self.scene, self.eye, point)
        return co.x, co.y, co.z


def gap(case_frame, case, points):
    """The least distance from points (world) to the case, in metres, and the point pair."""
    inv = case_frame.inverted()
    best = (1e9, None, None)
    for p in points:
        local = inv @ p
        hit = case["bvh"].find_nearest(local)
        if hit[0] is not None and hit[3] < best[0]:
            best = (hit[3], p, case_frame @ hit[0])
    return best


def placed(case_frame, case):
    """The case's mesh as a BVH where `case_frame` puts it in the world."""
    return BVHTree.FromPolygons([tuple(case_frame @ Vector(p)) for p in case["points"]], case["faces"])


def cuts(tree, other):
    """How many triangle pairs of two world BVHs intersect."""
    return len(tree.overlap(other)) if tree and other else 0

