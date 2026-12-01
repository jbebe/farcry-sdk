"""The map's banks on foot remade for the sheet: open, held in both hands; folded, on the game's own map motion.
Open, the whole sheet stands DISTANCE from the eye and PITCH below the level view, facing it, its side columns
bowed BOW toward the eye, so looked at, at an 87 degree field of view, it fills a 4:3 screen and a 16:9 one shows
the hands on its edges. SWAY of the bank's own sway of the map against the idle is kept, as a move of the sheet
in its own frame, and all of it as the map is taken out and put away, save that the sheet slides down and in,
without turning, as it is put away. The left hand holds the left edge as the idle's held the map's, and the right
one the right edge, mirrored. Banks that carry the map lowered hang the folded sheet from the left hand where
the bank has it. The open columns flex a little with each bank's rhythm, each to its own beat. Where a hand would
be past REACH of its arm the sheet comes toward the body. Folded, each bank's map clip is only written again for
the sheet's skeleton, its root where the game has the map in the left hand, which the plugin stacks the panels
on; the left hand moves out to the folded sheet's edge, the right arm and the compass in it are the game's.
Every bank keys sheet.py's Format bone with how it carries the sheet.

    blender -b --python hold.py -- <in.fc2model> <out.fc2model> open|folded
"""
import math
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tools", "BlenderFC2",
                                "tests"))
# Importing it evicts an installed copy of the add-on.
from _corpus import PACKAGE_ROOT  # noqa: F401

import bpy
from mathutils import Matrix, Quaternion, Vector

from addon import convert, export_mab, import_mab, import_xbg
from addon.import_mab import FIRST_FRAME, clip_for, timing
from addon.pack import Pack

argv = sys.argv[sys.argv.index("--") + 1:]
SOURCE, TARGET, FOLDED = argv[0], argv[1], argv[2] == "folded"
# How far the sheet's middle is from the eye, in metres, and how far below the level view, in degrees: its
# top edge near the horizon, so the sheet reaches from there down toward the legs and the view looks down to
# read it, held out on all but straight arms; the sheet's printed scale, render_map.py's SCALE, sizes it to
# fill the same view there. How far its side columns bow toward the eye on top of sheet.py's rest, in degrees.
DISTANCE, PITCH = 0.625, 40.0
BOW = 24.0
# How much nearer the eye the folded sheet is than the game's map, in metres.
CLOSER = 0.05
# How far behind the shown panel the plugin stacks the other eight, all told, in metres.
BLOCK = 0.02
# How far below the middle row's centre line the hands hold the side edges, in metres.
GRIP_HEIGHT = -0.03
# The idle's grip on the map: the point of the map's left edge its left hand holds, in the map's frame.
MAP_EDGE = Vector((-0.135, -0.127, 0.061))
# How much of the arm's length a hand may be from its shoulder: the arm all but straight, its elbow bent a
# little under 30 degrees.
REACH = 0.97
# How much of a bank's sway of the map, against the idle, the sheet keeps: two hands hold it steadier than
# one held the map; but all of it where the bank brings the map up or puts it away.
SWAY = 0.5
DRAW, HOLSTER = "_draw_", "_holster_"
# How far each open column flexes either way in a bank, in degrees.
FLEX = 1.2
# Banks whose map is carried lowered, and of those the ones whose right arm stays the map's own: running,
# it swings against the left.
LOWERED = ("_run_", "_slide")
OWN_RIGHT = ("_run_",)
# The Format bone's offset along the root's x, as fold.cpp reads it: held, lowered; along its y, how far the
# sheet is out of its stowed place beside the thigh in a vehicle, 0 stowed to 1 held, so a bank blending in
# from rest starts it stowed; and along its z, SEATED in a vehicle's banks, which seats the sheet from the
# bank's first frame.
FORMAT = "Format"
HELD_FORMAT, LOWERED_FORMAT = 0.0, 1.0
SEATED = 1.0
# Banks of the map in a vehicle, where the plugin sets the folded sheet over the seated knee and the right hand
# on it (seat.cpp): the hand is posed on its edge here only for the fingers' grip, at a resting place in the
# camera's frame on the thigh of a body seated as the banks' own standing legs cannot show, and the arm stays
# the game's. QUICK is how long, in seconds, the sheet takes to come out of its stowed place and go back.
VEHICLE = "vehicule"
VEHICLE_DRAW, VEHICLE_HOLSTER = "_drawvehicule_", "_holstervehicule_"
_TIP = math.radians(30.0)
VEHICLE_PLACE = Matrix(((1, 0, 0, 0.07),
                        (0, math.cos(_TIP), -math.sin(_TIP), 0.13),
                        (0, math.sin(_TIP), math.cos(_TIP), -0.59),
                        (0, 0, 0, 1)))
QUICK = 0.4
# The line before the grip seat.cpp's kGrip takes: the folded sheet's root in the right hand's frame.
GRIP_LINE = "VEHICLE_GRIP rows (x, y, z axes, place):"
# The bank the grip and the sheet's resting place are taken from.
IDLE = "_idle_"
FINGERS = ["%s0%d" % (finger, joint) for finger in ("Index", "Middle", "Ring", "Pinky", "Thumb") for joint in (1, 2, 3)]
ARM = ["Clavicle", "UpperArm", "Forearm"]
MIRRORED = ARM + ["Hand"] + FINGERS
# The right arm's bones whose skin is checked against the paper where it swings on its own.
SWINGING = {"R " + name for name in MIRRORED if name != "Clavicle"}
HELD = ["Hand"] + FINGERS
WRITTEN = ["R " + name for name in MIRRORED] + ["L " + name for name in ARM + ["Hand"]]
# Each column's panels, which side they bow to, and where in the bank's rhythm they flex.
COLUMNS = {"PanelL": (1, 0.0), "PanelTL": (1, 0.0), "PanelBL": (1, 0.0),
           "PanelR": (-1, 0.35), "PanelTR": (-1, 0.35), "PanelBR": (-1, 0.35)}
# The middle column's panels, which keep their rest but are written too.
STILL = ("PanelC", "PanelT", "PanelB")
# The sheet's bones a bank writes, after its root.
WRITTEN_SHEET = [*STILL, *COLUMNS, FORMAT]
# The body's rest pose is symmetric across world x, and so is the sheet across its own middle.
SIDES = Matrix.Diagonal((-1.0, 1.0, 1.0, 1.0))


def facing(distance):
    """The sheet below the eye, in the camera's frame (x right, y ahead, z up): its x along the camera's, its y
    up and leaning away as far as it is below, its front toward the eye."""
    down = math.radians(PITCH)
    return Matrix(((1, 0, 0, 0),
                   (0, math.sin(down), -math.cos(down), distance * math.cos(down)),
                   (0, math.cos(down), math.sin(down), -distance * math.sin(down)),
                   (0, 0, 0, 1)))


def node(obj, name):
    return obj.matrix_world @ convert.node_frame(obj.pose.bones[name].matrix)


def rest(obj, name):
    return obj.matrix_world @ convert.node_frame(obj.data.bones[name].matrix_local)


def target(name):
    empty = bpy.data.objects.new("target " + name, None)
    empty.rotation_mode = "QUATERNION"
    bpy.context.scene.collection.objects.link(empty)
    return empty


def key(empty, world, frame):
    location, rotation, _scale = world.decompose()
    empty.location, empty.rotation_quaternion = location, rotation
    empty.keyframe_insert("location", frame=frame)
    empty.keyframe_insert("rotation_quaternion", frame=frame)


def reach(armature, bone, empty, chain):
    ik = armature.pose.bones[bone].constraints.new("IK")
    ik.target, ik.chain_count = empty, chain


def clearance(sheet, half, points):
    """The least distance from any of the points to the folded sheet, a block one panel square at the root."""
    low, high = Vector((-half, -half, -BLOCK)), Vector((half, half, 0.0))
    into = sheet.inverted()
    return min(Vector([max(low[k] - p[k], 0.0, p[k] - high[k]) for k in range(3)]).length
               for p in (into @ point for point in points))


def swinging_skin(skins):
    """Where the skin the right arm's swinging bones carry lies now."""
    depsgraph = bpy.context.evaluated_depsgraph_get()
    points = []
    for skin in skins:
        groups = {group.index: group.name for group in skin.vertex_groups}
        evaluated = skin.evaluated_get(depsgraph)
        posed = evaluated.to_mesh()
        for vertex, moved in zip(skin.data.vertices, posed.vertices):
            if sum(g.weight for g in vertex.groups if groups.get(g.group) in SWINGING) > 0.5:
                points.append(evaluated.matrix_world @ moved.co)
        evaluated.to_mesh_clear()
    return points


def swaps(body):
    """What turns each left bone's node into its right twin's once both are reflected."""
    return {name: rest(body, "L " + name).inverted() @ SIDES @ rest(body, "R " + name) for name in MIRRORED}


def load(pack, bank, count=None):
    """The sheet, the body and its skin posed by the bank, its last frame and its frames a second, and its
    first `count` frames, or all."""
    bpy.ops.wm.read_factory_settings(use_empty=True)
    built = import_xbg.build(pack, "sheet", lod=0, with_textures=False)
    model, body = built["armature"], built["actor"]["armature"]
    loaded = import_mab.load(pack, bank, model, actor=built["actor"])
    last, rate = timing(clip_for(loaded["bank"], pack.rig(actor=True)))
    chest = rest(body, "Spine2").inverted() @ SIDES @ rest(body, "Spine2")
    frames = []
    for frame in range(last + 1 if count is None else count):
        bpy.context.scene.frame_set(frame + FIRST_FRAME)
        spine = node(body, "Spine2")
        frames.append({"map": node(model, model.pose.bones[0].name), "camera": node(body, "Camera"),
                       "across_chest": spine @ chest @ spine.inverted(),
                       "shoulders": {side: node(body, side + " UpperArm").translation.copy() for side in "LR"},
                       "left": {name: node(body, "L " + name) for name in MIRRORED}})
    return model, body, built["actor"]["parts"], last, rate, frames


def idle(pack):
    """The map in the camera's frame in the idle's first frame; the left hand's grip on the open sheet's left
    edge, in its column's frame, and on the folded sheet's, in the root's; half a panel; and how long an arm
    is."""
    model, body, _skins, _last, _rate, frames = load(pack, next(c["path"] for c in pack.clips if IDLE in c["path"]), 1)
    f = frames[0]
    corner = rest(model, model.pose.bones[0].name).inverted() @ rest(model, "UpperLeftCorner")
    panel = -corner.translation.x * 2 / 3

    def grip(edge):
        return {name: Matrix.Translation(edge - MAP_EDGE) @ f["map"].inverted() @ f["left"][name] for name in HELD}

    arm = sum((node(body, "L " + b).translation - node(body, "L " + a).translation).length
              for a, b in (("UpperArm", "Forearm"), ("Forearm", "Hand")))
    return (f["camera"].inverted() @ f["map"], grip(Vector((-panel, GRIP_HEIGHT, 0.0))),
            grip(Vector((-panel / 2, GRIP_HEIGHT, 0.0))), panel / 2, arm)


def eased(start, end, t):
    """The frame `t` of the way from one decomposed frame to another, eased in and out."""
    t = t * t * (3.0 - 2.0 * t)
    return Matrix.Translation(start[0].lerp(end[0], t)) @ start[1].slerp(end[1], t).to_matrix().to_4x4()


def key_format(model, carried, last, out=lambda frame: 1.0, seated=0.0):
    bone = model.pose.bones[FORMAT]
    for frame in range(last + 1):
        bone.location = convert.offset_to_bone(Vector((carried, out(frame), seated)))
        bone.keyframe_insert("location", frame=frame + FIRST_FRAME)


def remake_vehicle(pack, bank, folded_grip):
    """The folded sheet held by its right edge in the right hand, as the left holds the left one on foot,
    mirrored; the bank keys the fingers' grip, and on Format how far the sheet is out, eased from 0 to 1 over
    QUICK as the map is taken out and back as it is put away, and that it is seated. The arms are the
    vehicle's."""
    model, body, _skins, last, rate, frames = load(pack, bank)
    root = model.pose.bones[0]
    swap = swaps(body)

    def out(frame):
        ease = 0.5 - 0.5 * math.cos(math.pi * min(frame / (QUICK * rate), 1.0))
        return ease if VEHICLE_DRAW in bank else 1.0 - ease if VEHICLE_HOLSTER in bank else 1.0

    key_format(model, HELD_FORMAT, last, out, SEATED)
    sheet_target = target("sheet")
    for frame, f in enumerate(frames):
        key(sheet_target, f["camera"] @ VEHICLE_PLACE @ convert.BONE_AXES, frame + FIRST_FRAME)
    root.constraints.new("COPY_TRANSFORMS").target = sheet_target

    rights = {name: target("R " + name) for name in HELD}
    goals = []
    for frame in range(last + 1):
        bpy.context.scene.frame_set(frame + FIRST_FRAME)
        sheet = node(model, root.name)
        for name, empty in rights.items():
            key(empty, sheet @ SIDES @ folded_grip[name] @ swap[name] @ convert.BONE_AXES, frame + FIRST_FRAME)
        goals.append((sheet @ SIDES @ folded_grip["Hand"] @ swap["Hand"]).translation)
    for name, empty in rights.items():
        body.pose.bones["R " + name].constraints.new("COPY_ROTATION").target = empty
    reach(body, "R Forearm", rights["Hand"], 3)

    worst = 0.0
    for frame in range(last + 1):
        bpy.context.scene.frame_set(frame + FIRST_FRAME)
        worst = max(worst, (node(body, "R Hand").translation - goals[frame]).length)
    grip = node(body, "R Hand").inverted() @ node(model, root.name)
    export_mab.write(pack, bank, body, bones=["R " + name for name in FINGERS], lossless=True)
    export_mab.write(pack, bank, model, bones=[root.name, *WRITTEN_SHEET], lossless=True)
    print("%-55s %-7s %-6s %3d frames, the hand's grip off by at most %.1f mm; %s %s"
          % (bank.split("/")[-1], "vehicle", "folded", last + 1, worst * 1000.0, GRIP_LINE,
             [[round(grip[r][c], 5) for r in range(3)] for c in range(4)]))


def remake(pack, bank, resting, open_grip, folded_grip, half, arm):
    model, body, skins, last, _rate, frames = load(pack, bank)
    lowered = any(part in bank for part in LOWERED)
    own_right = any(part in bank for part in OWN_RIGHT)
    root = model.pose.bones[0]
    swap = swaps(body)
    scene = bpy.context.scene
    held = folded_grip if lowered else open_grip
    key_format(model, LOWERED_FORMAT if lowered else HELD_FORMAT, last)

    # The open columns' bow and flex, keyed first so the panels can be read where they are; lowered, the plugin
    # stacks them and the bank leaves them at rest.
    for name, (side, phase) in COLUMNS.items() if not lowered else ():
        bone = model.pose.bones[name]
        bone.rotation_mode = "QUATERNION"
        for frame in range(last + 1):
            angle = side * math.radians(BOW + FLEX * math.sin(2.0 * math.pi * (frame / (last + 1) + phase)))
            bone.rotation_quaternion = convert.to_bone(Quaternion((0.0, 1.0, 0.0), angle))
            bone.keyframe_insert("rotation_quaternion", frame=frame + FIRST_FRAME)

    # Where the sheet is: in front of the eye, swayed as the bank moves the map; or, lowered, where the left
    # hand puts its edge.
    share = 1.0 if DRAW in bank or HOLSTER in bank else SWAY
    held_out = facing(DISTANCE)
    if lowered:
        sheets = [f["left"]["Hand"] @ held["Hand"].inverted() for f in frames]
    else:
        placed = []
        for f in frames:
            location, rotation, _ = (resting.inverted() @ f["camera"].inverted() @ f["map"]).decompose()
            sway = Matrix.Translation(location * share) @ Quaternion().slerp(rotation, share).to_matrix().to_4x4()
            placed.append(held_out @ sway)
        if HOLSTER in bank:
            # Slid down and in to below where the bank's map ends, without turning.
            end = placed[-1].translation.copy()
            end.z = held_out.translation.z - abs(end.z - held_out.translation.z)
            held_at = held_out.decompose()
            placed = [eased(held_at, (end, held_at[1], held_at[2]), frame / last) for frame in range(last + 1)]
        sheets = [f["camera"] @ p for f, p in zip(frames, placed)]
    sheet_target = target("sheet")
    for frame, sheet in enumerate(sheets):
        key(sheet_target, sheet @ convert.BONE_AXES, frame + FIRST_FRAME)
    root.constraints.new("COPY_TRANSFORMS").target = sheet_target

    # Each hand on its edge, the right one mirrored from the left and set on its own edge; a held sheet comes
    # toward the body where a hand would be out of reach.
    chested = [] if own_right else MIRRORED if lowered else ARM
    rights = {} if own_right else {name: target("R " + name) for name in MIRRORED}
    left = target("L Hand")
    brought, worst, out = 0.0, {"left": 0.0, "right": 0.0}, 0.0
    goals = []
    for frame, f in enumerate(frames):
        scene.frame_set(frame + FIRST_FRAME)
        sheet = node(model, root.name)
        edge_l, edge_r = (sheet, sheet) if lowered else (node(model, "PanelL"), node(model, "PanelR"))
        lefts = ({name: f["left"][name] for name in HELD} if lowered
                 else {name: edge_l @ held[name] for name in HELD})
        goal = {name: f["across_chest"] @ f["left"][name] @ swap[name] for name in chested}
        if not lowered:
            across = sheet @ SIDES @ sheet.inverted()
            settle = edge_r @ (across @ edge_l @ SIDES).inverted()
            goal.update({name: settle @ across @ lefts[name] @ swap[name] for name in HELD})
        move = Vector()
        if not lowered:
            for side, hand in (("L", lefts["Hand"]), ("R", goal["Hand"])):
                to_shoulder = f["shoulders"][side] - hand.translation
                out = max(out, to_shoulder.length / arm)
                excess = to_shoulder.length - REACH * arm
                if excess > move.length:
                    move = to_shoulder.normalized() * excess
            brought = max(brought, move.length)
            key(sheet_target, Matrix.Translation(move) @ sheet @ convert.BONE_AXES, frame + FIRST_FRAME)
        shift = Matrix.Translation(move)
        key(left, shift @ lefts["Hand"] @ convert.BONE_AXES, frame + FIRST_FRAME)
        for name, empty in rights.items():
            key(empty, (shift if name in HELD else Matrix.Identity(4)) @ goal[name] @ convert.BONE_AXES,
                frame + FIRST_FRAME)
        goals.append({"left": (shift @ lefts["Hand"]).translation,
                      "right": (shift @ goal["Hand"]).translation if rights else None})

    # Each arm reaches its hand with its elbow and shoulder, its collarbone keeping the bank's pose; a lowered
    # sheet is far down, and the collarbone helps.
    chain = 3 if lowered else 2
    body.pose.bones["L Hand"].constraints.new("COPY_ROTATION").target = left
    reach(body, "L Forearm", left, chain)
    for name, empty in rights.items():
        body.pose.bones["R " + name].constraints.new("COPY_ROTATION").target = empty
    if rights:
        reach(body, "R Forearm", rights["Hand"], chain)

    clear = math.inf
    for frame in range(last + 1):
        scene.frame_set(frame + FIRST_FRAME)
        reached = {"left": node(body, "L Hand").translation, "right": node(body, "R Hand").translation}
        for side in worst:
            if goals[frame][side] is not None:
                worst[side] = max(worst[side], (reached[side] - goals[frame][side]).length)
        if own_right:
            clear = min(clear, clearance(node(model, root.name), half, swinging_skin(skins)))
    export_mab.write(pack, bank, body, bones=[b for b in WRITTEN if not (own_right and b.startswith("R "))],
                     lossless=True)
    export_mab.write(pack, bank, model, bones=[root.name, *WRITTEN_SHEET], lossless=True)
    reached = ("hands out to %3.0f%% of the arm before the sheet is brought in %.1f cm" % (out * 100, brought * 100)
               if not lowered else "hung from the left hand")
    if own_right:
        reached += ", the right arm's skin %.1f cm clear of it" % (clear * 100)
    print("%-55s %-7s %-6s %3d frames, %s; off target by at most: left %.1f mm, right %.1f mm"
          % (bank.split("/")[-1], "lowered" if lowered else "held", "open", last + 1,
             reached, worst["left"] * 1000.0, worst["right"] * 1000.0))


def carry(pack, bank, half):
    """The bank's map clip written again for the sheet's skeleton: its root where the game has the map, brought
    CLOSER toward the eye so the left hand is behind it, held, its panels at rest for the plugin to stack. The left
    hand is moved out along the map to the folded sheet's edge, wider than the game's map, keeping its turn; the
    right arm and the compass stay the game's."""
    model, body, _skins, last, _rate, frames = load(pack, bank)
    root = model.pose.bones[0]
    key_format(model, HELD_FORMAT, last)
    sheet_target, left = target("sheet"), target("L Hand")
    goals = []
    for frame, f in enumerate(frames):
        toward = (f["camera"].translation - f["map"].translation).normalized()
        key(sheet_target, Matrix.Translation(toward * CLOSER) @ f["map"] @ convert.BONE_AXES, frame + FIRST_FRAME)
        hand = Matrix.Translation(f["map"].to_3x3() @ Vector((-half - MAP_EDGE.x, 0.0, 0.0))) @ f["left"]["Hand"]
        key(left, hand @ convert.BONE_AXES, frame + FIRST_FRAME)
        goals.append(hand.translation)
    root.constraints.new("COPY_TRANSFORMS").target = sheet_target
    # A lowered map is held on an all but straight arm, which the collarbone helps reach out.
    body.pose.bones["L Hand"].constraints.new("COPY_ROTATION").target = left
    reach(body, "L Forearm", left, 3 if any(part in bank for part in LOWERED) else 2)
    worst = 0.0
    for frame in range(last + 1):
        bpy.context.scene.frame_set(frame + FIRST_FRAME)
        worst = max(worst, (node(body, "L Hand").translation - goals[frame]).length)
    export_mab.write(pack, bank, body, bones=["L " + name for name in ARM + ["Hand"]], lossless=True)
    export_mab.write(pack, bank, model, bones=[root.name, *WRITTEN_SHEET], lossless=True)
    print("%-55s %-7s %-6s %3d frames, the left hand %.1f cm out, off target by at most %.1f mm"
          % (bank.split("/")[-1], "carried", "folded", last + 1, (half + MAP_EDGE.x) * 100, worst * 1000.0))


pack = Pack.load(SOURCE)
resting, open_grip, folded_grip, half, arm = idle(pack)
for clip in pack.clips:
    if VEHICLE in clip["path"]:
        remake_vehicle(pack, clip["path"], folded_grip)
    elif FOLDED:
        carry(pack, clip["path"], half)
    else:
        remake(pack, clip["path"], resting, open_grip, folded_grip, half, arm)
pack.save(TARGET)
