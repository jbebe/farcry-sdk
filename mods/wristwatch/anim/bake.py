"""The eight watch banks remade for a watch worn on the back of the left wrist.

Left arm: the hold, and a blend to or from it timed by the stock clip's left-hand travel. Right arm: where
the stock hand is near the held watch, its place against that watch carried onto the worn one, the grip
shrunk to the 50% bezel, the hand lifted off the left arm by the least that clears it; elsewhere as stock.
Camera, spine and the rest are never written.

    blender -b --python bake.py -- <avatar.fc2model> <stock.fc2model> <worn.fc2model> <out.fc2model> <log.json>
        [<bank> ...]
"""
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from left import *  # noqa: F401,F403
from right import *  # noqa: F401,F403

from addon import export_mab
from addon.pack import Pack, stem, timing

ARGS = sys.argv[sys.argv.index("--") + 1:]
AVATAR, STOCK, WORN, TARGET, LOG = ARGS[:5]
BANKS = {
    "draw_+000fw_watch_i1": "raise", "draw_+000fw_watchbedroll_i1": "raise", "holster_+000fw_watch_i1": "lower",
    "idle_+000fw_watch_i1": "breathe", "rotate_+000fw_watchbedroll_i1": "hold",
    "transitionccw_+000fw_watch_i1": "hold", "transitioncw_+000fw_watch_i1": "hold",
    "agree_+000fw_watchbedroll_i1": "carry",
}
ONLY = ARGS[5:] or list(BANKS)
MOUNT = os.path.join(HERE, "..", "model", "mount.json")
FOLDER = "graphics/characters/_common/animations/equipment/equipped_gadget/watch/"
# How far the dial's centre is before the eye, in metres: the dial fills the share of the view it had
# in the study at 65% size, 50.7 mm across at 154 mm.
DEPTH = 0.12
WRITTEN = LEFT_BONES + RIGHT_BONES


def apply(stage, rec, over):
    """Pose the arm as `rec` (every bone's basis) with `over` ({bone: quaternion}) on top."""
    for name, (location, rotation) in rec.items():
        pb = stage.arm.pose.bones[name]
        pb.location = location
        pb.rotation_quaternion = rotation
    for name, q in over.items():
        stage.arm.pose.bones[name].rotation_quaternion = q
    bpy.context.view_layer.update()


def travel_fraction(points):
    """How far along its total path the hand is at each frame."""
    steps = [0.0]
    for a, b in zip(points, points[1:]):
        steps.append(steps[-1] + (b - a).length)
    return [s / steps[-1] if steps[-1] > 1e-6 else 1.0 for s in steps]


def left_bases(kind, stock, hold):
    """The left arm's basis per frame for a bank of this kind, and how far each frame is into the hold."""
    n = len(stock)
    quats = [{name: s["rec"][name][1] for name in LEFT_BONES} for s in stock]
    if kind in ("raise", "lower"):
        fraction = travel_fraction([s["left_hand"] for s in stock])
        anchor = quats[0] if kind == "raise" else quats[-1]
        weights = fraction if kind == "raise" else [1.0 - x for x in fraction]
        return [{name: anchor[name].slerp(hold[name], w) for name in LEFT_BONES} for w in weights], weights
    if kind == "hold":
        return [dict(hold) for _ in range(n)], [1.0] * n
    # Breathing, or the confirm: the stock motion away from its first frame on top of the hold.
    out = []
    for q in quats:
        frame = {}
        for name in LEFT_BONES:
            if name == "L Clavicle":
                frame[name] = hold[name]
            else:
                frame[name] = (hold[name].to_matrix() @ (quats[0][name].inverted() @ q[name]).to_matrix()).to_quaternion()
        out.append(frame)
    return out, [1.0] * n


stage = Stage(AVATAR, STOCK, WORN, MOUNT, FOLDER)
stage.light()
left, right = Left(stage), Right(stage)
mw = stage.arm.matrix_world

# The hold, solved once from the stock hold's pose.
stage.stock_bank("idle_+000fw_watch_i1")
stage.frame(0)
spine = stage.arm.pose.bones["Spine2"].matrix.copy()
eye = stage.eye.matrix_world.copy()
start = matrix_to_rotvec(stage.record()["L UpperArm"][1].to_matrix())
params, cost = left.solve(spine, eye, start, DEPTH)
hold = left.basis(params)
print("hold: depth %.3f cost %.2f params %s" % (DEPTH, cost, np.round(params, 3).tolist()))

pack = stage.pack
log = {"hold": {"depth": DEPTH, "params": params.tolist(), "cost": cost}, "scale": right.scale, "banks": {}}


def stock_pass(bank):
    """What the stock bank does, frame by frame, against the stock held watch."""
    last = stage.stock_bank(bank)
    frames = []
    for f in range(last + 1):
        stage.frame(f)
        cf = stage.case_frame(stage.case_stock)
        groups, _trees, _verts = stage.arm_points()
        right_pts = [v for g, vs in groups.items() if g.startswith("R ") for v in vs][::3]
        gaps = {}
        for digit in DIGITS:
            pts = groups.get("R %s03" % digit)
            gaps[digit] = gap(cf, stage.case_stock, pts)[0] if pts else None
        frames.append({
            "rec": stage.record(), "cf": cf.copy(), "hand": mw @ stage.arm.pose.bones["R Hand"].matrix,
            "left_hand": stage.world_point("L Hand"),
            "tips": {d: stage.world_point("R %s03" % d, "tail") for d in DIGITS},
            "gap": gap(cf, stage.case_stock, right_pts)[0], "gaps": gaps,
            "clavicle": stage.arm.pose.bones["R Clavicle"].matrix.copy()})
    return frames


def retarget(d, clavicle_pose, w):
    """The right arm's bases for one frame, hand and tips a fraction `w` of the way from the stock
    ones to their places against the worn watch, and what was measured."""
    cs, cfw = d["cf"], stage.case_frame(stage.case_worn)
    inv = cs.inverted()
    tips = {k: inv @ v for k, v in d["tips"].items()}
    mid = (tips["Thumb"] + tips["Index"]) / 2
    shift = right.map_point(mid) - mid
    hand_local = inv @ d["hand"]
    away = 1.0 if ((hand_local.translation + shift) - right.cw).dot(right.nw) >= 0 else -1.0
    goals = {k: cfw @ right.map_point(v) for k, v in tips.items()}
    stock = {name: d["rec"][name][1] for name in RIGHT_BONES}

    def state(lift):
        placed = cfw @ (Matrix.Translation(shift + right.nw * away * lift) @ hand_local)
        turn = d["hand"].to_quaternion().slerp(placed.to_quaternion(), w)
        spot = d["hand"].translation.lerp(placed.translation, w)
        target = mw.inverted() @ Matrix.LocRotScale(spot, turn, None)
        bases, hand = right.solve_arm(clavicle_pose, target, stock)
        bases.update({n: stock[n] for n in RIGHT_BONES if n not in bases})
        error = {}
        for digit in DIGITS:
            delta, miss = right.solve_digit(digit, hand, stock | bases,
                                        mw.inverted() @ d["tips"][digit].lerp(goals[digit], w))
            error[digit] = miss
            bases.update(right.with_delta(digit, stock, delta))
            if digit == "Index":
                for other in ("Middle", "Ring", "Pinky"):
                    bases.update(right.with_delta(other, stock, delta))
        apply(stage, d["rec"], dict(d["left_bases"]) | bases)
        return bases, error

    # The tips are put on the rim only where the hand is wholly the worn watch's.
    for _ in range(3 if w > 0.999 else 0):
        bases, error = state(0.0)
        groups, _t, _v = stage.arm_points()
        for digit in DIGITS:
            pts = groups.get("R %s03" % digit)
            if pts and d["gaps"][digit] is not None:
                found, p, q = gap(cfw, stage.case_worn, pts)
                move = (q - p)
                if move.length > 1e-9:
                    goals[digit] = goals[digit] + move.normalized() * (found - d["gaps"][digit]) * 0.9
    lift = 0.0
    while True:
        bases, error = state(lift)
        groups, trees, _v = stage.arm_points()
        overlaps = len(trees["L"].overlap(trees["R"]))
        if overlaps == 0 or lift >= LIFT_MAX:
            break
        lift += LIFT_STEP
    gaps = {digit: gap(cfw, stage.case_worn, groups["R %s03" % digit])[0] for digit in DIGITS}
    return bases, {"lift_mm": lift * 1000, "overlaps": overlaps, "tip_miss_mm": {k: v * 1000 for k, v in error.items()},
                   "gap_mm": {k: v * 1000 for k, v in gaps.items()},
                   "stock_gap_mm": {k: (v or 0) * 1000 for k, v in d["gaps"].items()}}


def write_participants(path, roots):
    """The hidden stock watch's clips, so its root is the worn watch's root at every frame.

    The own clip (`watch` on `L Hand`) holds the root in the left hand's frame; the reference clip (`watch`
    on `R Hand`, which the right hand's IK path aims at) holds the right hand in the watch's frame, so the
    path finds the hand where it was baked. Both are written with the writer's own encoder, since the
    add-on's `write` picks only the clip that is not a reference.
    """
    bank = pack.clip(path)
    skeleton = stage.stock["pack"].rig()
    for record in bank["participants"]:
        if record["name"].lower() != "watch":
            continue
        clip = bank["clips"][record["clip"]]
        last, rate = timing(clip)
        mine = [r[1] if record.get("reference") else r[0] for r in roots]
        if len(mine) != last + 1:
            raise ValueError("%s: a participant clip of %d frames against %d baked" % (path, last + 1, len(mine)))
        quats = []
        for m in mine:
            q = m.to_quaternion()
            if quats and q.dot(quats[-1]) < 0:
                q.negate()
            quats.append(q)
        export_mab._fill(clip, skeleton, ({0: quats}, {0: [m.translation.copy() for m in mine]}), last, rate, True, 0.002)
    pack.replace_clip(path, bank)


def bake(bank):
    kind = BANKS[bank]
    path = stage.bank(bank)
    stock = stock_pass(bank)
    bases, depth = left_bases(kind, stock, hold)
    stage.hide_stock_watch()
    stage.arm.animation_data.action = None
    results, final, check, roots = [], [], [], []
    for f, d in enumerate(stock):
        d["left_bases"] = bases[f]
        apply(stage, d["rec"], d["left_bases"])
        stage.place_worn()
        # The right hand follows the worn watch only once the left arm is most of the way to it.
        w = follow_weight(d["gap"]) * smooth(depth[f] * 2.0 - 0.5)
        clavicle = stage.arm.pose.bones["R Clavicle"].matrix.copy()
        out = dict(d["left_bases"])
        info = {"follow": w, "stock_min_gap_mm": d["gap"] * 1000}
        if w > 0.0:
            new, measured = retarget(d, clavicle, w)
            info.update(measured)
            for name in RIGHT_BONES:
                out[name] = new[name]
        else:
            for name in RIGHT_BONES:
                out[name] = d["rec"][name][1]
        apply(stage, d["rec"], out)
        stage.place_worn()
        check.append([list(node(stage.arm, TWIST).translation), list(node(stage.arm, "R Hand").translation)])
        worn = node(stage.watch, "Watch")
        roots.append((node(stage.arm, "L Hand").inverted() @ worn, worn.inverted() @ node(stage.arm, "R Hand")))
        results.append(info)
        final.append(out)
    touches_right = any(r["follow"] > 0.0 for r in results)
    names = LEFT_BONES + (RIGHT_BONES if touches_right else [])
    action = bpy.data.actions.new(stem(path) + "_baked")
    action[import_mab.PROP_BANK] = path
    stage.arm.animation_data.action = action
    for f, out in enumerate(final):
        for name in names:
            pb = stage.arm.pose.bones[name]
            pb.rotation_mode = "QUATERNION"
            pb.rotation_quaternion = out[name]
            pb.keyframe_insert("rotation_quaternion", frame=f + FIRST_FRAME)
    export_mab.write(pack, path, stage.arm, bones=names, lossless=True)
    write_participants(path, roots)
    # What the written bank plays back as against what was solved.
    import_mab.load(pack, path, stage.arm)
    worst = 0.0
    for f, (twist, hand) in enumerate(check):
        stage.frame(f)
        worst = max(worst, (node(stage.arm, TWIST).translation - Vector(twist)).length,
                    (node(stage.arm, "R Hand").translation - Vector(hand)).length)
    follow = [r["follow"] for r in results]
    print("%-34s %-7s %3d frames, right arm followed %2d, readback error %.3f mm"
          % (bank, kind, len(stock), sum(1 for x in follow if x > 0), worst * 1000))
    log["banks"][bank] = {"kind": kind, "frames": len(stock), "right_written": touches_right,
                          "readback_mm": worst * 1000, "per_frame": results}


for bank in ONLY:
    bake(bank)
pack.save(TARGET)
json.dump(log, open(LOG, "w"), indent=1, default=float)
print("wrote", TARGET)

