"""How deep each first-person arm set's skin goes into the strap's inner face, over the rest pose and the
frames of the banks given: the arm skinned by hand, with the forearm's four twist bones taking their share
of the hand's roll (1.0, 0.75, 0.5 and 0.25 from the wrist up), the strap carried by the twist bone it
is bound to. Writes each arm's worst depth, where and in which pose, and each strap vertex's worst depth.
Run by hand, not by build-model.ps1: on the strap strap.py makes without a clearance.json, its output is the
clearance.json strap.py then reads; on the strap with it, the clearance-after.json fit.py reports. Arms and banks
are packs from `jackall-cli fc2model export ... --rig <pelvis_ref.skeleton> --no-actor`, the banks as --clip
paths on Warren's avatar.

    blender -b --python clearance.py -- <strap.json> <clearance.json> [<name>=<arm.fc2model> ...] [<banks.fc2model> ...]
"""
import json
import math
import os
import re
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from arm import BASELINE, BINS, SIDE_PARTS, WATCH_BONE, Arm, crossings, evaluated

import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree

from addon import import_mab
from addon.import_mab import FIRST_FRAME
from addon.pack import Pack, stem

STRAP, TARGET, *ITEMS = sys.argv[sys.argv.index("--") + 1:]
ARMS = [item.split("=", 1) for item in ITEMS if "=" in item]
PACKS = [item for item in ITEMS if "=" not in item]
# Each forearm twist bone's share of the hand's roll about the forearm.
SHARES = {WATCH_BONE: 1.0, "L M Forearm twist": 0.75, "L U Forearm twist D": 0.5, "L B Forearm twist": 0.25}
FOREARM, HAND = "L Forearm", "L Hand"
# Every STEP-th frame of a bank is measured, and its last. Aim offsets are blended onto other banks, not posed.
STEP = 3
SKIPPED = ("aimoffset", "aimironoffset")
# A skin crossing farther than this beyond a strap vertex is another part of the body, not the skin under it.
WINDOW = 0.02
# The poses seen constantly - the idles, aiming, walking, running and the watch hold - which size the strap's
# clearance; every other clip is an extreme one, measured and reported apart.
CONSTANT = re.compile(r"^(rest$|(idle|wsafeidle|idleready|aimcycle|aimcyclec|aimironcycle|walk|walkc|walkcrh|walkiron|"
                      r"wsafewalk|run|sprint|rotate|transitioncw|transitionccw)_)")
# How far the plugin seats the watch along the dial normal on the arms with a seat of their own, in metres.
SEATS = {"Josip": -0.0048, "Warren (characters)": -0.0032}


def rotation_y(angle):
    c, s = math.cos(angle), math.sin(angle)
    return np.array([[c, 0, s, 0], [0, 1, 0, 0], [-s, 0, c, 0], [0, 0, 0, 1]])


class Skin:
    """The left arm's shell skinned on the CPU, so the twist bones can be posed freely."""

    def __init__(self, arm):
        self.armature = arm.armature
        self.names = [b.name for b in arm.armature.data.bones]
        index = {name: i for i, name in enumerate(self.names)}
        self.rest = {b.name: np.array(b.matrix_local) for b in arm.armature.data.bones}
        self.world = np.array(arm.armature.matrix_world)
        to_arm = np.linalg.inv(self.world)
        points, weights, tris = [], [], []
        for obj in arm.built["parts"]:
            if obj.name.replace("_AVATAR_LOD0", "") not in arm.shell_keys:
                continue
            mesh = obj.data
            local = to_arm @ np.array(obj.matrix_world)
            co = np.array([v.co[:] for v in mesh.vertices])
            base = sum(len(p) for p in points)
            points.append(co @ local[:3, :3].T + local[:3, 3])
            groups = [g.name for g in obj.vertex_groups]
            block = np.zeros((len(co), len(self.names)))
            for v in mesh.vertices:
                for g in v.groups:
                    if groups[g.group] in index:
                        block[v.index, index[groups[g.group]]] = g.weight
            weights.append(block)
            mesh.calc_loop_triangles()
            tris += [[base + i for i in t.vertices] for t in mesh.loop_triangles]
        self.points = np.vstack(points)
        self.weights = np.vstack(weights)
        total = self.weights.sum(1)
        self.weights /= np.where(total > 0, total, 1)[:, None]
        self.used = np.where(self.weights.sum(0) > 0)[0]
        # The triangles wholly on the left arm and hand, by each vertex's strongest bone.
        left = np.array([self.names[i].startswith("L ") and any(p in self.names[i] for p in SIDE_PARTS)
                         for i in self.weights.argmax(1)])
        self.tris = np.array([t for t in tris if left[t].all()])

    def matrices(self, twists):
        """Every bone's skinning matrix from the armature's evaluated pose, the twist bones posed by hand."""
        ev = self.armature.evaluated_get(bpy.context.evaluated_depsgraph_get())
        pose = {pb.name: np.array(pb.matrix) for pb in ev.pose.bones}
        q = ev.pose.bones[HAND].matrix_basis.to_quaternion()
        roll = 2 * math.atan2(q.y, q.w)
        roll = (roll + math.pi) % (2 * math.pi) - math.pi
        if twists:
            forearm = pose[FOREARM] @ np.linalg.inv(self.rest[FOREARM])
            for name, share in SHARES.items():
                pose[name] = forearm @ self.rest[name] @ rotation_y(share * roll)
        return {name: pose[name] @ np.linalg.inv(self.rest[name]) for name in self.names}, roll

    def skinned(self, matrices):
        """The shell's vertices in the world, linear blend skinning as the armature modifier does."""
        stack = np.array([matrices[name] for name in self.names])[self.used]
        moved = np.einsum("bij,vj->vbi", stack[:, :3, :3], self.points) + stack[:, :3, 3][None]
        blended = np.einsum("vb,vbi->vi", self.weights[:, self.used], moved)
        return blended @ self.world[:3, :3].T + self.world[:3, 3]


def poses(arm):
    """(label, frame setter) for the rest pose and each measured frame of every bank."""
    armature = arm.armature
    yield "rest", lambda: None
    for path in PACKS:
        pack = Pack.load(path)
        for entry in pack.clips:
            name = stem(entry["path"])
            if not name.startswith("1stge_uppb_") or any(s in name for s in SKIPPED):
                continue
            try:
                loaded = import_mab.load(pack, entry["path"], armature)
            except ValueError as error:
                print("clearance: skipped %s: %s" % (name, error), flush=True)
                continue
            last = import_mab.timing(loaded["clip"])[0]
            label = name[len("1stge_uppb_"):].replace("_+000fw", "").replace("_i1", "")
            for frame in sorted(set(range(0, last + 1, STEP)) | {last}):
                def setter(frame=frame):
                    bpy.context.scene.frame_set(FIRST_FRAME + frame)
                    bpy.context.view_layer.update()
                yield "%s@%d" % (label, frame), setter
            armature.animation_data.action = None
            bpy.data.actions.remove(loaded["action"])


strap = json.load(open(STRAP))
points = np.array(strap["positions"])
reference = Arm(dict(ARMS)[BASELINE])
centre, along, normal, across = (np.array(v) for v in (reference.centre, reference.along, reference.normal, reference.across))
offset = points - centre
round_arm = np.arctan2(offset @ across, offset @ normal)
angles = np.degrees(round_arm)
underside = np.abs(angles) > 90
report = {}
for name, path in ARMS:
    arm = Arm(path)
    skin = Skin(arm)
    worst = np.full(len(points), -WINDOW)
    top, count = [], 0
    for label, setter in poses(arm):
        setter()
        matrices, _ = skin.matrices(twists=True)
        if count == 1:
            plain, _ = skin.matrices(twists=False)
            body = next(o for o in arm.built["parts"] if o.name.replace("_AVATAR_LOD0", "") in arm.shell_keys)
            drawn = np.array([v.co[:] for v in evaluated(body).vertices])
            mine = skin.skinned(plain)[:len(drawn)]
            print("clearance: %s hand-skinning against Blender's, worst vertex %.4f mm" % (
                name, np.abs(mine - drawn).max() * 1000), flush=True)
        count += 1
        shell = skin.skinned(matrices)
        bvh = BVHTree.FromPolygons([tuple(p) for p in shell], [tuple(t) for t in skin.tris])
        carry = skin.world @ matrices[WATCH_BONE] @ np.linalg.inv(skin.world)
        place = (points + SEATS.get(name, 0.0) * normal) @ carry[:3, :3].T + carry[:3, 3]
        origin0 = carry[:3, :3] @ centre + carry[:3, 3]
        axis = carry[:3, :3] @ along
        depth = np.full(len(points), -WINDOW)
        for i, point in enumerate(place):
            relative = point - origin0
            lengthwise = float(relative @ axis)
            flat = relative - axis * lengthwise
            radius = float(np.linalg.norm(flat))
            origin = Vector(origin0 + axis * lengthwise)
            direction = Vector(flat / radius)
            reach = [(Vector(h) - origin).length for h in crossings(bvh, origin, direction)]
            reach = [t for t in reach if t <= radius + WINDOW]
            if reach:
                depth[i] = max(reach) - radius
        constant = bool(CONSTANT.match(label))
        if constant:
            worst = np.maximum(worst, depth)
        under = depth[underside]
        top.append((float(depth.max()), label, float(angles[depth.argmax()]), constant,
                    float(under.max()), float(angles[underside][under.argmax()])))
    top.sort(reverse=True)

    def summary(entries):
        best, low = entries[0], max(entries, key=lambda t: t[4])
        return {"poses": len(entries), "sinking_poses": sum(1 for t in entries if t[0] > 0),
                "worst_mm": round(best[0] * 1000, 2), "worst_at_deg": round(best[2]), "worst_pose": best[1],
                "underside_mm": round(low[4] * 1000, 2), "underside_at_deg": round(low[5]), "underside_pose": low[1]}

    report[name] = {
        **summary([t for t in top if t[3]]),
        "extreme": summary([t for t in top if not t[3]]),
        "vertex_depth_m": [float(d) for d in worst],
        "by_pose_mm": {t[1]: [round(t[0] * 1000, 1), round(t[2])] for t in top},
    }
    print("clearance: %s constant poses worst %.2f mm at %+d deg in %s; extreme clips worst %.2f mm in %s" % (
        name, report[name]["worst_mm"], report[name]["worst_at_deg"], report[name]["worst_pose"],
        report[name]["extreme"]["worst_mm"], report[name]["extreme"]["worst_pose"]), flush=True)
# The worst depth over every arm in each bin of angle round the arm, the table strap.py pushes the strap out by.
table = np.full(BINS, -WINDOW)
np.maximum.at(table, np.minimum(((round_arm + np.pi) / (2 * np.pi) * BINS).astype(int), BINS - 1),
              np.max([r["vertex_depth_m"] for r in report.values()], axis=0))
with open(TARGET, "w") as handle:
    json.dump({"arms": report, "worst_depth_m_by_bin": [float(d) for d in table]}, handle, indent=1)
print("clearance: %d arms" % len(report), flush=True)
