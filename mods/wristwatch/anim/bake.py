"""The eight watch banks remade for a watch worn on the inside of the left wrist.

The left arm brings the worn watch's dial onto the stock watch's dial in every frame (left.py); the hand lies
open, bent at the wrist to clear the right hand. The right thumb and index tips are brought from the stock
bezel onto the worn one's rim (right.py). The right arm and hand, its other fingers, the camera and every
other bone keep their stock tracks, and the hidden stock watch's own clip is rewritten so the watch stays
where the stock bank has it, so the right hand's IK path aims where it always did; its reference clip stays
stock. A bank the game loops is made to loop: its last frame is its first.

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
from addon.pack import stem, timing

ARGS = sys.argv[sys.argv.index("--") + 1:]
AVATAR, STOCK, WORN, TARGET, LOG = ARGS[:5]
ONLY = ARGS[5:] or list(BANKS)
# The banks MOVE plays in a loop (m_loopOverride).
LOOPING = ("idle_+000fw_watch_i1",)
# The bank whose still hold the arm is first solved at, and the wrist's bends tried for the hold, in degrees.
HOLD_BANK = "rotate_+000fw_watchbedroll_i1"
EXTENSIONS = range(0, 71, 10)
DEVIATIONS = range(-30, 21, 10)
# How many frames of a bank in the hold the wrist's clearance is judged at; the banks whose right hand
# moves over the dial are judged at every frame.
SAMPLES = 6
EVERY_FRAME = ("rotate_+000fw_watchbedroll_i1", "transitionccw_+000fw_watch_i1", "transitioncw_+000fw_watch_i1")
# Away from the hold, what is tried, least first, where the left hand meets the right hand: an extra wrist
# bend in degrees of extension and radial deviation, the fingers as planned (0) or the open hand's curl
# scaled by CURLS (1 on); and the frames to either side it is held, then eased over.
CURLS = (0.0, 1.0, 4.0)
NUDGE_PASSES = 4
NUDGES = sorted(((e, r, o) for o in range(len(CURLS) + 1) for e in range(-30, 41, 10) for r in range(-20, 21, 10)),
                key=lambda k: math.hypot(k[0], k[1]) + 15 * k[2])
NUDGE_HELD, NUDGE_EASE = 1, 3
# How many times the arm's path is smoothed and solved again, and the smoothing's width in frames.
SETTLE, SETTLE_SIGMA = 4, 1.5
# A bone that turns less than this is written still; the writer's own threshold holds a breathing arm still.
export_mab.STILL_ROTATION = 1e-9
# A vertex's dominant group: the left hand with its fingers, the left forearm, the right forearm, hand and
# fingers, and the right thumb and index.
PIECES = {"left hand": lambda g: g.startswith("L ") and (g == "L Hand" or g[2:] in FINGERS),
          "left forearm": lambda g: g.startswith("L ") and "Forearm" in g,
          "right": lambda g: side_of(g) == "R", "right digits": lambda g: g in RIGHT_FINGER_BONES}


def apply(rec, over):
    """Pose the arm as `rec` (every bone's basis) with `over` ({bone: quaternion}) on top."""
    for name, (location, rotation) in rec.items():
        pb = stage.arm.pose.bones[name]
        pb.location = location
        pb.rotation_quaternion = rotation
    for name, q in over.items():
        stage.arm.pose.bones[name].rotation_quaternion = q
    bpy.context.view_layer.update()


def travel_fraction(points):
    """How far along its total path a point is at each frame."""
    steps = [0.0]
    for a, b in zip(points, points[1:]):
        steps.append(steps[-1] + (b - a).length)
    return [s / steps[-1] if steps[-1] > 1e-6 else 1.0 for s in steps]


def stock_pass(bank):
    """The stock bank frame by frame: every bone's basis, the stock watch, the spine, the right hand and the
    thumb's and index's tips' gaps to the stock bezel."""
    last = stage.stock_bank(bank)
    frames = []
    for f in range(last + 1):
        stage.frame(f)
        case = stage.case_frame(stage.case_stock)
        groups, _t, _v = stage.arm_points()
        frames.append({"rec": stage.record(), "watch": node(stage.held, "Watch"), "case": case,
                       "spine": stage.arm.pose.bones["Spine2"].matrix.copy(),
                       "right": {name: node(stage.arm, name) for name in RIGHT_BONES},
                       "stock_gap": {d: gap(case, stage.case_stock, groups["R %s03" % d])[0] for d in DIGITS}})
    return frames


def solve_arm(frames, kind, hold, loop):
    """The arm's parameters per frame, solved outward from the hold, each frame kept near its neighbour's
    solution moved as the stock arm moves, the watch's turn about its face pulled only as far as the frame
    is into the hold; and the miss."""
    order = list(range(len(frames)))
    if kind == "raise":
        order.reverse()
    weights = progress(frames, kind)
    params, misses, x, before = [None] * len(frames), [None] * len(frames), hold, None
    for f in order:
        d = frames[f]
        prior = left.prior(d["rec"])
        steady = x if before is None else x + (prior - before)
        x, _cost, miss = left.solve(d["spine"], left.target(d["watch"]), prior, steady, steady, TURN * weights[f])
        params[f], misses[f], before = x, miss, prior
    # Where the arm had to change its configuration within a frame, the change is spread over the frames
    # around it: the path smoothed, and every frame solved again near it. A loop's path drifts through the
    # arm's spare freedom; the drift is taken out first and the path smoothed round the wrap.
    for _ in range(SETTLE):
        path = gaussian(close_loop(params) if loop else params, SETTLE_SIGMA, loop)
        for f, d in enumerate(frames):
            params[f], _cost, misses[f] = left.solve(d["spine"], left.target(d["watch"]), left.prior(d["rec"]),
                                                     path[f], path[f], TURN * weights[f])
    return params, misses


def progress(frames, kind):
    """How far into the hold each frame is: 1 throughout but in a raise or a lower, which go by the stock
    watch's travel."""
    if kind not in ("raise", "lower"):
        return [1.0] * len(frames)
    fraction = travel_fraction([d["watch"].translation for d in frames])
    return [smooth(x) for x in (fraction if kind == "raise" else [1.0 - x for x in fraction])]


def hand_pose(d, p, wrist):
    """The left hand's and fingers' bases: the stock ones' bend and curl blended toward the open hand bent
    by `wrist` as the frame goes into the hold."""
    stock = d["rec"]
    e0, r0 = left.wrist_of(stock["L Hand"][1])
    bend = (e0 + (wrist[0] - e0) * p, r0 + (wrist[1] - r0) * p)
    fingers = {name: stock[name][1].slerp(q, p) for name, q in left.open_fingers().items()}
    return bend, fingers


def clearance(trees):
    """Overlapping triangle pairs of the left hand and of the left forearm with the right side."""
    right = trees["right"]
    return {piece: len(trees[piece].overlap(right)) if trees[piece] and right else 0
            for piece in ("left hand", "left forearm")}


def choose_wrist(cases):
    """The wrist's bend for the hold that clears the right hand in the most sampled hold frames, the
    least bent of those; and the overlaps per bend tried."""
    tried = {}
    for e in EXTENSIONS:
        for r in DEVIATIONS:
            hits = 0
            for d, p, right_bases in cases:
                apply(d["rec"], left.basis(p, math.radians(e), math.radians(r), left.open_fingers()) | right_bases)
                _g, trees, _v = stage.arm_points(PIECES)
                hits += clearance(trees)["left hand"]
            tried[(e, r)] = hits
    best = min(tried, key=lambda k: (tried[k], abs(k[0] - 15) + abs(k[1])))
    return (math.radians(best[0]), math.radians(best[1])), tried


def clear_hand(frames, final, right_bases, loop):
    """The left hand taken off the right hand wherever they meet: per frame the least extra wrist bend, with
    the fingers as planned or wholly open, that clears it (or leaves the fewest overlaps), held over the
    frames around it and eased (round the wrap for a loop)."""
    shapes = [{}] + [left.open_fingers(curled) for curled in CURLS]
    nudges = []
    for f, d in enumerate(frames):
        base = left.wrist_of(final[f]["L Hand"])
        best = None
        for e, r, shape in NUDGES:
            apply(d["rec"], final[f] | shapes[shape] | right_bases[f]
                  | {"L Hand": left.hand(base[0] + math.radians(e), base[1] + math.radians(r))})
            _g, trees, _v = stage.arm_points(PIECES)
            hits = clearance(trees)["left hand"]
            if best is None or hits < best[0]:
                best = (hits, (e, r, shape))
            if hits == 0:
                break
        nudges.append(best[1])

    def reach(g, f):
        apart = abs(g - f)
        if loop:
            apart = min(apart, len(frames) - 1 - apart)
        return 1.0 if apart <= NUDGE_HELD else smooth(1.0 - (apart - NUDGE_HELD) / (NUDGE_EASE + 1.0))

    for g in range(len(frames)):
        spread = [(reach(g, f) * math.radians(n[0]), reach(g, f) * math.radians(n[1])) for f, n in enumerate(nudges)]
        e, r = max(spread, key=lambda k: math.hypot(*k))
        base = left.wrist_of(final[g]["L Hand"])
        final[g]["L Hand"] = left.hand(base[0] + e, base[1] + r)
        weight, shape = max((reach(g, f), n[2]) for f, n in enumerate(nudges) if n[2]) if any(
            n[2] for n in nudges) else (0.0, 0)
        for name, q in shapes[shape].items():
            final[g][name] = final[g][name].slerp(q, weight)
    return sum(1 for n in nudges if n != (0, 0, 0))


def write_own_clip(path, roots):
    """The hidden stock watch's own clip (`watch` on `L Hand`): its root in the left hand's frame per frame."""
    bank = pack.clip(path)
    skeleton = stage.stock["pack"].rig()
    record = next(r for r in bank["participants"] if r["name"].lower() == "watch" and not r.get("reference"))
    clip = bank["clips"][record["clip"]]
    last, rate = timing(clip)
    if len(roots) != last + 1:
        raise ValueError("%s: a participant clip of %d frames against %d baked" % (path, last + 1, len(roots)))
    quats = []
    for m in roots:
        q = m.to_quaternion()
        if quats and q.dot(quats[-1]) < 0:
            q.negate()
        quats.append(q)
    export_mab._fill(clip, skeleton, ({0: quats}, {0: [m.translation.copy() for m in roots]}), last, rate, True, 0.002)
    pack.replace_clip(path, bank)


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
        a.to_quaternion().rotation_difference(b.to_quaternion()).angle)


def kept_entries(before, after, written):
    """The bones a rewrite was to leave alone whose clip entries are not identical, value for value."""
    def entries(clip):
        out = {}
        for section in ("constant_rotations", "keyframe_rotations", "constant_translations", "animated_translations"):
            for e in clip.get(section) or ():
                out[(section, e["bone"])] = e
        return out
    names = {b["id"]: b["name"] for b in pack.rig()["bones"]}
    a, b = entries(before), entries(after)
    return sorted({names[k[1]] for k in set(a) | set(b) if names[k[1]] not in written and a.get(k) != b.get(k)})


def readback(path, frames, solved_watch, written):
    """What the written bank plays back as: the worn watch against what was solved, the right hand against
    the stock one, the hidden watch against the stock watch, and the right hand its IK path implies."""
    bank = pack.clip(path)
    import_mab.load(pack, path, stage.arm)
    records = [r for r in bank["participants"] if r["name"].lower() == "watch"]
    worst = {k: 0.0 for k in ("worn_mm", "worn_deg", "right_mm", "right_deg", "hidden_mm", "hidden_deg",
                              "ik_hand_mm", "ik_hand_deg")}

    def keep(key, mm, deg):
        worst[key + "_mm"], worst[key + "_deg"] = max(worst[key + "_mm"], mm), max(worst[key + "_deg"], deg)

    for f, d in enumerate(frames):
        stage.frame(f)
        keep("worn", *apart(left.watch_frame(stage.arm.pose.bones["L Forearm"].matrix), solved_watch[f]))
        for name in (n for n in RIGHT_BONES if n not in RIGHT_FINGER_BONES):
            keep("right", *apart(node(stage.arm, name), d["right"][name]))
        for record in records:
            clip = bank["clips"][record["clip"]]
            if record.get("reference"):
                keep("ik_hand", *apart(d["watch"] @ root_at(clip, f), d["right"]["R Hand"]))
            else:
                keep("hidden", *apart(node(stage.arm, "L Hand") @ root_at(clip, f), d["watch"]))
    stock_clip = clip_for(stage.stock["pack"].clip(path), pack.rig())
    worst["changed_untouched_bones"] = kept_entries(stock_clip, clip_for(bank, pack.rig()), written)
    worst["reference_clip_stock"] = all(
        bank["clips"][r["clip"]] == stage.stock["pack"].clip(path)["clips"][r["clip"]] for r in records if r.get("reference"))
    return worst


def bake(bank, wrist):
    kind = BANKS[bank]
    path = stage.bank(bank)
    frames, params, misses, right_bases = solved[bank]
    weights = progress(frames, kind)
    stage.arm.animation_data.action = None
    final, roots, worn, report = [], [], [], []
    for f, d in enumerate(frames):
        bend, fingers = hand_pose(d, weights[f], wrist)
        final.append(left.basis(params[f], bend[0], bend[1], fingers))
    # A bend eased over a frame's neighbours can put the hand into the right one there; so again, until none.
    nudged = 0
    for _ in range(NUDGE_PASSES):
        found = clear_hand(frames, final, right_bases, bank in LOOPING)
        nudged += found
        if not found:
            break
    for f, d in enumerate(frames):
        apply(d["rec"], final[f] | right_bases[f])
        groups, trees, _v = stage.arm_points(PIECES)
        stage.place_worn()
        worn.append(stage.watch.matrix_world.copy())
        roots.append(node(stage.arm, "L Hand").inverted() @ d["watch"])
        case = stage.case_frame(stage.case_worn)
        mm, tilt, turn = misses[f]
        report.append({"miss_mm": mm * 1000, "tilt_deg": math.degrees(tilt), "turn_deg": math.degrees(turn),
                       "hold": weights[f], "wrist_deg": [math.degrees(x) for x in left.wrist_of(final[f]["L Hand"])],
                       "joints": left.joints(params[f]), "overlaps": clearance(trees),
                       "stock_gap_mm": {k: v * 1000 for k, v in d["stock_gap"].items()},
                       "gap_mm": {k: 1000 * gap(case, stage.case_worn, groups["R %s03" % k])[0] for k in DIGITS},
                       "into_watch": cuts(trees["right digits"], placed(case, stage.whole_worn))})
    names = LEFT_BONES + RIGHT_FINGER_BONES
    action = bpy.data.actions.new(stem(path) + "_baked")
    action[import_mab.PROP_BANK] = path
    stage.arm.animation_data.action = action
    for f, out in enumerate(final):
        for name, q in (out | right_bases[f]).items():
            pb = stage.arm.pose.bones[name]
            pb.rotation_mode = "QUATERNION"
            pb.rotation_quaternion = q
            pb.keyframe_insert("rotation_quaternion", frame=f + FIRST_FRAME)
    export_mab.write(pack, path, stage.arm, bones=names, lossless=True)
    write_own_clip(path, roots)
    back = readback(path, frames, worn, names)
    steps = [max(abs(np.degrees(a - b))) for a, b in zip(params, params[1:])] or [0.0]
    worst_miss = max(report, key=lambda r: r["miss_mm"])
    print("%-32s %3d frames: dial miss worst %.1f mm, tilt %.1f deg, turn %.1f to %.1f deg; joint step %.1f deg; "
          "wrist eased off the right hand in %d frames, overlaps hand %d forearm %d; readback worn %.3f mm, "
          "right %.3f mm %.3f deg, hidden watch %.3f mm %.3f deg, IK hand %.2f mm %.2f deg, untouched changed %s, "
          "reference stock %s" % (
              bank, len(frames), worst_miss["miss_mm"], max(r["tilt_deg"] for r in report),
              min(r["turn_deg"] for r in report), max(r["turn_deg"] for r in report), max(steps), nudged,
              max(r["overlaps"]["left hand"] for r in report), max(r["overlaps"]["left forearm"] for r in report),
              back["worn_mm"], back["right_mm"], back["right_deg"], back["hidden_mm"], back["hidden_deg"],
              back["ik_hand_mm"], back["ik_hand_deg"], back["changed_untouched_bones"] or "none",
              back["reference_clip_stock"]))
    log["banks"][bank] = {"kind": kind, "frames": len(frames), "nudged_frames": nudged, "readback": back,
                          "per_frame": report}
    touching = {k: [r["gap_mm"][k] for r in report if r["stock_gap_mm"][k] <= NEAR * 1000] for k in DIGITS}
    print("%s tips: %s; thumb and index into the watch at most %d triangle pairs" % (bank, ", ".join(
        "%s touches the stock bezel in %d frames, the worn rim at %s" % (
            k.lower(), len(g), "%.1f to %.1f mm" % (min(g), max(g)) if g else "-") for k, g in touching.items()),
        max(r["into_watch"] for r in report)))
    if bank in LOOPING:
        whole = [out | right_bases[f] for f, out in enumerate(final)]
        seam = {name: [math.degrees(whole[a][name].rotation_difference(whole[b][name]).angle) for a, b in
                       ((-1, 0), (-2, -1), (0, 1))] for name in names}
        log["banks"][bank]["seam_deg"] = seam
        print("%s loops: worst turn from the last frame to the first %.3f deg (%s); steps either side at most "
              "%.3f deg" % (bank, *max((v[0], k) for k, v in seam.items()), max(max(v[1:]) for v in seam.values())))


stage = Stage(AVATAR, STOCK, WORN, MOUNT, FOLDER)
stage.light()
left, right = Left(stage), Right(stage)
pack = stage.pack
log = {"banks": {}}

# The hold, solved once from everywhere at the still bank, then every bank from it.
stage.stock_bank(HOLD_BANK)
stage.frame(0)
d = {"rec": stage.record(), "watch": node(stage.held, "Watch"), "spine": stage.arm.pose.bones["Spine2"].matrix.copy()}
hold, cost, miss = left.solve_anywhere(d["spine"], left.target(d["watch"]), left.prior(d["rec"]))
log["hold"] = {"params": hold.tolist(), "miss_mm": miss[0] * 1000, "tilt_deg": math.degrees(miss[1]),
               "turn_deg": math.degrees(miss[2]), "joints": left.joints(hold)}
print("hold: miss %.2f mm, tilt %.2f deg, turn %.1f deg; joints %s" % (
    miss[0] * 1000, math.degrees(miss[1]), math.degrees(miss[2]),
    {k: round(v, 1) for k, v in log["hold"]["joints"].items()}))

solved = {}
stage.hide_stock_watch()
for bank in ONLY:
    frames = stock_pass(bank)
    params, misses = solve_arm(frames, BANKS[bank], hold, bank in LOOPING)
    # The right thumb and index against the left forearm and the watch, which the left hand does not move.
    weights, plain = progress(frames, BANKS[bank]), []
    for f, d in enumerate(frames):
        bend, fingers = hand_pose(d, weights[f], (0.0, 0.0))
        plain.append(left.basis(params[f], bend[0], bend[1], fingers))
    solved[bank] = (frames, params, misses, right.bake(frames, plain, apply, bank in LOOPING))

# The wrist's bend for the hold, judged over every bank's frames in the hold against the right hand as baked.
cases = []
for bank in ONLY:
    frames, params, _m, right_bases = solved[bank]
    weights = progress(frames, BANKS[bank])
    held = [f for f in range(len(frames)) if weights[f] > 0.999]
    for f in held if bank in EVERY_FRAME else held[::max(1, len(held) // SAMPLES)]:
        cases.append((frames[f], params[f], right_bases[f]))
wrist, tried = choose_wrist(cases)
log["wrist"] = {"extension_deg": math.degrees(wrist[0]), "radial_deg": math.degrees(wrist[1]),
                "tried": {"%d,%d" % k: v for k, v in tried.items()}}
print("wrist: extension %.0f deg, radial deviation %.0f deg, hand overlaps over %d frames %d (none bent: %d)" % (
    math.degrees(wrist[0]), math.degrees(wrist[1]), len(cases), tried[(round(math.degrees(wrist[0])),
                                                                         round(math.degrees(wrist[1])))], tried[(0, 0)]))

for bank in ONLY:
    bake(bank, wrist)
pack.save(TARGET)
json.dump(log, open(LOG, "w"), indent=1, default=float)
print("wrote", TARGET)
