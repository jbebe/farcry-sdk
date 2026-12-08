"""Renders and measures frames of the baked banks from the player's eye, with the worn watch at its mount.

    blender -b --python review.py -- <baked.fc2model> <stock.fc2model> <worn.fc2model> <out folder>
"""
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from stage import *  # noqa: F401,F403

from addon.pack import timing

BAKED, STOCK, WORN, OUT = sys.argv[sys.argv.index("--") + 1:]
MOUNT = os.path.join(HERE, "..", "model", "mount.json")
FOLDER = "graphics/characters/_common/animations/equipment/equipped_gadget/watch/"
BANKS = ["draw_+000fw_watch_i1", "draw_+000fw_watchbedroll_i1", "holster_+000fw_watch_i1", "idle_+000fw_watch_i1",
         "rotate_+000fw_watchbedroll_i1", "transitionccw_+000fw_watch_i1", "transitioncw_+000fw_watch_i1",
         "agree_+000fw_watchbedroll_i1"]
# How many frames each bank is shown at.
SHOWN = {"draw_+000fw_watch_i1": 8, "draw_+000fw_watchbedroll_i1": 8, "holster_+000fw_watch_i1": 6,
         "idle_+000fw_watch_i1": 3, "rotate_+000fw_watchbedroll_i1": 8, "transitionccw_+000fw_watch_i1": 5,
         "transitioncw_+000fw_watch_i1": 5, "agree_+000fw_watchbedroll_i1": 6}
RAY = Vector((0.31, 0.52, 0.79)).normalized()


def inside(tree, point):
    """Whether a point is inside a closed mesh, by the parity of ray hits."""
    hits, origin = 0, point
    while True:
        hit = tree.ray_cast(origin, RAY)
        if hit[0] is None:
            return hits % 2 == 1
        hits += 1
        origin = hit[0] + RAY * 1e-5
        if hits > 20:
            return False


def depth(tree, points):
    """The deepest any of the points sits inside the mesh, in metres."""
    worst = 0.0
    for p in points:
        if inside(tree, p):
            worst = max(worst, tree.find_nearest(p)[3])
    return worst


os.makedirs(OUT, exist_ok=True)
stage = Stage(BAKED, STOCK, WORN, MOUNT, FOLDER)
stage.light()
stage.hide_stock_watch()
log = {}
for bank in BANKS:
    path = stage.bank(bank)
    import_mab.load(stage.pack, path, stage.arm)
    last = timing(clip_for(stage.pack.clip(path), stage.pack.rig()))[0]
    count = min(SHOWN[bank], last + 1)
    frames = sorted({round(i * last / (count - 1)) for i in range(count)})
    log[bank] = []
    for f in frames:
        stage.frame(f)
        stage.place_worn()
        cf = stage.case_frame(stage.case_worn)
        groups, trees, verts = stage.arm_points()
        right_pts = verts["R"][::2]
        left_pts = verts["L"][::2]
        entry = {"frame": f, "overlaps": len(trees["L"].overlap(trees["R"])),
                 "right_in_left_mm": 1000 * depth(trees["L"], right_pts),
                 "left_in_right_mm": 1000 * depth(trees["R"], left_pts)}
        inv = cf.inverted()
        case = stage.case_worn["bvh"]
        worst = 0.0
        for p in [v for g, vs in groups.items() if g.startswith("R ") for v in vs]:
            local = inv @ p
            hit = case.find_nearest(local)
            if hit[0] is not None and hit[3] < 0.004:
                n = hit[1]
                if (local - hit[0]).dot(n) < 0:
                    worst = max(worst, hit[3])
        entry["right_in_case_mm"] = worst * 1000
        gaps = {}
        for digit in ("Thumb", "Index"):
            pts = groups.get("R %s03" % digit)
            gaps[digit] = 1000 * gap(cf, stage.case_worn, pts)[0] if pts else None
        entry["gap_mm"] = gaps
        entry["shown"] = round(1000 * (stage.eye.matrix_world.inverted() @ (cf @ Vector((0, 0, 0)))).length, 1)
        log[bank].append(entry)
        stage.render(os.path.join(OUT, "%s_f%02d.png" % (bank.split("_")[0] + "_" + bank.split("_")[2], f)))
    print(bank, [(e["frame"], e["overlaps"], round(e["right_in_left_mm"], 1), e["gap_mm"]) for e in log[bank]])

# What the banks tell the engine's IK path: the hidden stock watch's root against the worn watch's, and
# the right hand the reference clip implies against the baked one, over every frame of every bank.
def root_at(clip, frame):
    """A participant clip's root bone (id 0) at a frame, as a matrix: the file's own translation and turn."""
    turn = next((e for e in clip.get("keyframe_rotations") or () if e["bone"] == 0), None)
    if turn is None:
        value = next(e for e in clip["constant_rotations"] if e["bone"] == 0)["value"]
        q = Quaternion((value[3], value[0], value[1], value[2]))
    else:
        frames, values = turn["frames"], turn["values"]
        after = next((i for i, k in enumerate(frames) if k >= frame), len(frames) - 1)
        before = max(after - 1, 0) if frames[after] > frame else after
        quats = [Quaternion((values[4 * i + 3], values[4 * i], values[4 * i + 1], values[4 * i + 2])) for i in (before, after)]
        span = frames[after] - frames[before]
        q = quats[0].slerp(quats[1], (frame - frames[before]) / span if span else 0.0)
    move = next((e for e in clip.get("animated_translations") or () if e["bone"] == 0), None)
    t = Vector(move["values"][3 * frame:3 * frame + 3]) if move else Vector(
        next(e for e in clip["constant_translations"] if e["bone"] == 0)["value"])
    return Matrix.Translation(t) @ q.to_matrix().to_4x4()


def apart(a, b):
    """Millimetres and degrees between two world matrices."""
    return 1000 * (a.translation - b.translation).length, math.degrees(
        (a.to_quaternion().rotation_difference(b.to_quaternion())).angle)


hidden = {}
for bank in BANKS:
    path = stage.bank(bank)
    import_mab.load(stage.pack, path, stage.arm)
    held = stage.pack.clip(path)
    last = timing(clip_for(held, stage.pack.rig()))[0]
    records = [p for p in held["participants"] if p["name"].lower() == "watch"]
    worst = {"root_mm": 0.0, "root_deg": 0.0, "hand_mm": 0.0, "hand_deg": 0.0}
    for f in range(last + 1):
        stage.frame(f)
        stage.place_worn()
        worn = node(stage.watch, "Watch")
        for record in records:
            clip = held["clips"][record["clip"]]
            if record.get("reference"):
                implied = worn @ root_at(clip, f)
                mm, deg = apart(implied, node(stage.arm, "R Hand"))
                worst["hand_mm"], worst["hand_deg"] = max(worst["hand_mm"], mm), max(worst["hand_deg"], deg)
            else:
                at = node(stage.arm, "L Hand") @ root_at(clip, f)
                mm, deg = apart(at, worn)
                worst["root_mm"], worst["root_deg"] = max(worst["root_mm"], mm), max(worst["root_deg"], deg)
    worst["clips"] = [("reference" if r.get("reference") else "own", r["bone"]) for r in records]
    hidden[bank] = worst
    print("hidden watch", bank, worst)
log["hidden_watch"] = hidden

# The engine turns the forearm's twist bones toward the hand through constraints this rig does not play.
# At the idle's hold: how much the hand turns against the forearm, then where the dial would go were the
# twist bone turned by k of the hand's full turn, and by k of its roll alone (which is what a roll-only
# constraint takes): the dial normal's angle off the eye axis and the watch's shift in millimetres.
from left import Left
import_mab.load(stage.pack, stage.bank("idle_+000fw_watch_i1"), stage.arm)
stage.frame(0)
pose = stage.arm.pose.bones
log["hand_vs_forearm_deg"] = dict(zip(("roll", "bend"), Left(stage).hand_vs_forearm(pose["L Forearm"].matrix, pose["L Hand"].matrix)))
print("hand against forearm at the hold (roll, bend):", log["hand_vs_forearm_deg"])
bone_rot = lambda m: m.to_quaternion()
rest_rot = lambda name: stage.rest[name].to_quaternion()
forearm = bone_rot(pose["L Forearm"].matrix) @ rest_rot("L Forearm").inverted()
hand = bone_rot(pose["L Hand"].matrix) @ rest_rot("L Hand").inverted()
extra = forearm.inverted() @ hand
long_axis = rest_rot("L Forearm") @ Vector((0, 1, 0))
twist = 2.0 * math.atan2(extra.axis.dot(long_axis) * math.sin(extra.angle / 2), math.cos(extra.angle / 2))
eye_axis = stage.eye.matrix_world.to_3x3() @ Vector((0, 0, 1))
twist_pos = pose[TWIST].matrix.translation
sens = {}


def dial_at(turn):
    local = Matrix.Translation(twist_pos) @ (turn @ rest_rot(TWIST)).to_matrix().to_4x4()
    placed = stage.arm.matrix_world @ convert.node_frame(local) @ stage.mount
    normal = placed.to_3x3() @ Vector((0, -1, 0))
    return placed, math.degrees(normal.angle(eye_axis))


base, _tilt = dial_at(forearm)
for follow in ("full", "roll"):
    for k in (0.0, 0.25, 0.5, 1.0):
        part = Quaternion().slerp(extra, k) if follow == "full" else Quaternion(long_axis, k * twist)
        placed, tilt = dial_at(forearm @ part)
        sens["%s k=%.2f" % (follow, k)] = {"dial_tilt_deg": tilt,
                                           "dial_shift_mm": 1000 * ((placed @ stage.dial) - (base @ stage.dial)).length}
        if follow == "full" and k in (0.0, 1.0):
            stage.watch.matrix_world = placed
            bpy.context.view_layer.update()
            stage.render(os.path.join(OUT, "twist_k%d.png" % round(k * 100)))
log["twist_sensitivity"] = sens
print("twist sensitivity", sens)
json.dump(log, open(os.path.join(OUT, "review.json"), "w"), indent=1, default=float)
