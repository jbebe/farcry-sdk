"""How each first-person arm set takes the watch the strap was fitted to on Warren Clyde's arm: the
distance from the forearm axis to the surface under the watch's centre, the mean radius of the
surface round the strap's ring, how deep the fitted strap sinks into the surface, and any wristwear
the arm's mesh carries. Writes fit.json, fit.md and each arm's seat offset.

    blender -b --python fit.py -- <strap.json> <clearance before.json> <clearance after.json> <fit.json> <fit.md> <seats.json>
        <name>=<arm.fc2model> ...
"""
import json
import math
import os
import sys

import numpy as np
from mathutils import Vector

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from arm import BASELINE, LIMIT, STATION, WEAR_SPAN, WORN, Arm, crossings, tree

STRAP, BEFORE, AFTER, JSON_PATH, MARKDOWN, SEATS, *ARMS = sys.argv[sys.argv.index("--") + 1:]
# The offset in millimetres within which the one fit serves.
TOLERANCE = 3.0
ANGLES, STRIPS = 72, 5
# How far up the arm from the wrist the profile along the back of the wrist runs, in millimetres, and the
# height over the baseline arm at which a cuff counts.
PROFILE, CUFF = 60, 1.0


def measure(name, path, strap_points):
    arm = Arm(path)
    heads, wrist, along, normal, across = arm.heads, arm.wrist, arm.along, arm.normal, arm.across
    meshes, materials, shell_keys, wear = arm.meshes, arm.materials, arm.shell_keys, arm.wear
    centre, plane, surface_at, from_axis = arm.centre, arm.plane, arm.surface_at, arm.from_axis
    strap_width = float(np.ptp(strap_points @ np.array(along)))
    wear_trees = {key: tree([meshes[key]]) for key, _ in wear}
    under_watch = crossings(arm.shell, centre + normal * (WORN * LIMIT), -normal * WORN)
    surface_centre = from_axis(under_watch[0])

    skin_ring, outer_ring, covers = [], [], []
    for strip in range(STRIPS):
        shift = strap_width * (strip / (STRIPS - 1) - 0.5)
        for step in range(ANGLES):
            angle = 2 * math.pi * step / ANGLES
            inner, outer = surface_at(centre + along * shift, normal * math.cos(angle) + across * math.sin(angle))
            if inner is not None:
                skin_ring.append(inner)
                outer_ring.append(outer)
                covers.append((outer - inner, (math.degrees(angle) + 180) % 360 - 180))

    # How far each strap vertex lies inside the shell's outermost surface, round the axis through the centre.
    depth, sunk_at = [], []
    for point in strap_points:
        offset = Vector(point) - centre
        lengthwise = offset.dot(along)
        flat = offset - along * lengthwise
        direction = (normal * flat.dot(normal) + across * flat.dot(across)).normalized()
        _, outer = surface_at(centre + along * lengthwise, direction)
        if outer is not None:
            depth.append(outer - from_axis(centre + along * lengthwise + flat))
            sunk_at.append(math.degrees(math.atan2(flat.dot(across), flat.dot(normal))))

    # The outermost surface along the back of the wrist from the wrist up the arm, every 2 mm.
    profile = []
    for step in range(0, PROFILE + 1, 2):
        _, outer = surface_at(centre + along * (STATION - step / 1000.0), normal)
        profile.append(None if outer is None else outer * 1000)

    # Wristwear: how far it stands over the shell at the watch's centre, if it is there.
    worn = []
    for key, span in wear:
        hits = crossings(wear_trees[key], centre + normal * (WORN * LIMIT), -normal * WORN)
        worn.append({"object": key, "material": materials[key], "vertices": len(meshes[key].vertices),
                     "from_wrist_mm": [round(s * 1000, 1) for s in span],
                     "over_surface_at_watch_mm": round((from_axis(hits[0]) - surface_centre) * 1000, 1) if hits else None})
    return {
        "name": name,
        "shell_objects": [{"object": key, "material": materials[key], "vertices": len(meshes[key].vertices)}
                          for key in shell_keys],
        "wristwear": worn,
        "back_profile_mm": profile,
        "strap_from_wrist_mm": [round((STATION - strap_width / 2) * 1000, 1), round((STATION + strap_width / 2) * 1000, 1)],
        "wrist": [round(c, 5) for c in wrist],
        "twist_bone_head": [round(c, 5) for c in heads["L D Forearm twist U"]],
        "axis": [round(c, 5) for c in along],
        "centre": [round(c, 5) for c in centre],
        "section_semi_axes_mm": [round(float((plane.max(0) - plane.min(0))[i]) / 2 * 1000, 1) for i in range(2)],
        "watch_centre_mm": round(surface_centre * 1000, 2),
        "ring_mm": round(float(np.mean(outer_ring)) * 1000, 2),
        "cover_over_skin_max_mm": round(max(covers)[0] * 1000, 2),
        "cover_over_skin_at_deg": round(max(covers)[1], 0),
        "strap_inside_surface_max_mm": round(max(depth) * 1000, 2),
        "strap_inside_at_deg": round(sunk_at[depth.index(max(depth))], 0),
        "strap_vertices_inside": int(sum(1 for d in depth if d > 0)),
        "strap_vertices": len(depth),
    }


before, after = (json.load(open(path))["arms"] for path in (BEFORE, AFTER))
strap = json.load(open(STRAP))
points = np.array(strap["positions"])
rows = [measure(*item.split("=", 1), points) for item in ARMS]
baseline = next(r for r in rows if r["name"] == BASELINE)
for row in rows:
    row["delta_centre_mm"] = round(row["watch_centre_mm"] - baseline["watch_centre_mm"], 2)
    row["delta_ring_mm"] = round(row["ring_mm"] - baseline["ring_mm"], 2)
    notes = []
    if abs(row["delta_centre_mm"]) <= TOLERANCE:
        notes.append("the one fit serves")
    else:
        notes.append("seat the watch %+.1f mm along the dial normal" % row["delta_centre_mm"])
    if abs(row["delta_ring_mm"]) > TOLERANCE:
        notes.append("its strap ring is %+.1f mm of radius off" % row["delta_ring_mm"])
    if row["strap_inside_surface_max_mm"] > 0:
        notes.append("the strap sinks up to %.1f mm into the arm at %+.0f deg from the dial normal%s (%d of %d vertices)" % (
            row["strap_inside_surface_max_mm"], row["strap_inside_at_deg"],
            ", on the underside" if abs(row["strap_inside_at_deg"]) > 90 else "", row["strap_vertices_inside"],
            row["strap_vertices"]))
    bulge = [(2 * i, p - b) for i, (p, b) in enumerate(zip(row["back_profile_mm"], baseline["back_profile_mm"]))
             if p is not None and b is not None and p - b > CUFF]
    row["cuff_edge_from_wrist_mm"] = max(s for s, _ in bulge) if bulge else None
    row["cuff_height_mm"] = round(max(h for _, h in bulge), 1) if bulge else None
    if bulge:
        gap = row["strap_from_wrist_mm"][0] - row["cuff_edge_from_wrist_mm"]
        clearance = ("%.0f mm short of the strap's near edge" % gap if gap > 0
                     else "burying the strap's near %.0f mm" % -gap)
        notes.append("a cuff over the back of the wrist ends %d mm from the wrist, up to %.1f mm over the baseline arm, %s" % (
            row["cuff_edge_from_wrist_mm"], row["cuff_height_mm"], clearance))
    if row["cover_over_skin_max_mm"] >= 1.0:
        notes.append("a cover stands up to %.1f mm over the skin at %+.0f deg%s" % (
            row["cover_over_skin_max_mm"], row["cover_over_skin_at_deg"],
            ", on the underside" if abs(row["cover_over_skin_at_deg"]) > 90 else ""))
    for wear in row["wristwear"]:
        low, high = row["strap_from_wrist_mm"]
        overlap = max(0.0, min(wear["from_wrist_mm"][1], high) - max(wear["from_wrist_mm"][0], low))
        notes.append("its own wristwear %s (%d vertices, %.0f to %.0f mm from the wrist) overlaps the strap along "
                     "%.0f of its %.0f mm" % (wear["object"], wear["vertices"], wear["from_wrist_mm"][0],
                                              wear["from_wrist_mm"][1], overlap, high - low))
    row["verdict"] = "; ".join(notes)

table = ["| Arm | Axis to surface under the watch (mm) | Against " + BASELINE + " | Mean surface radius at the ring (mm) | Against " + BASELINE + " | Verdict |",
         "|---|---|---|---|---|---|"]
for row in rows:
    table.append("| %s | %.1f | %+.1f | %.1f | %+.1f | %s |" % (
        row["name"], row["watch_centre_mm"], row["delta_centre_mm"], row["ring_mm"], row["delta_ring_mm"],
        row["verdict"]))
with open(JSON_PATH, "w") as handle:
    json.dump(rows, handle, indent=1)
# Each arm's seat in metres along the dial normal: none within the tolerance, else the difference to 0.1 mm.
with open(SEATS, "w") as handle:
    json.dump({r["name"]: 0.0 if abs(r["delta_centre_mm"]) <= TOLERANCE else round(r["delta_centre_mm"] / 1000, 4)
               for r in rows}, handle, indent=1)
HEADER = """# Wristwatch fit on each first-person arm

Written by `fit.py` from the built watch and the ten arm meshes. The watch and its strap are fitted to Warren Clyde's
left wrist: the watch's centre %d mm from the wrist, its strap running %.0f to %.0f mm from it. Measured on each arm at
rest, in millimetres:

- **Axis to surface under the watch**: the distance from the forearm axis (elbow to wrist) to the arm's outermost
  surface under the watch's centre, along the dial normal.
- **Mean surface radius at the ring**: the mean distance from that axis to the outermost surface round the strap's
  ring, %d angles at %d places along the strap's width.
- The arm's outermost surface leaves out wristwear, a small object of the mesh lying within %d mm of the wrist.

Rule: within %.0f mm of Warren Clyde's number the one fit serves. Beyond it, the offset along the dial normal that
would seat the watch is the difference of the first number, a positive one outward. A cuff or glove buries the strap
where its edge reaches the strap's near edge.

""" % (STATION * 1000, rows[0]["strap_from_wrist_mm"][0], rows[0]["strap_from_wrist_mm"][1], ANGLES, STRIPS,
       WEAR_SPAN * 1000, TOLERANCE)
MOTION = """
## The strap in motion

Written from `clearance.py`. The strap rides the bone `L D Forearm twist U`; the skin is skinned to the hand and
the forearm's four twist bones, which take 1.0, 0.75, 0.5 and 0.25 of the hand's roll from the wrist up. Depth is how
far the skin's outermost surface lies beyond the strap's inner face along a ray from the strap's axis, in millimetres;
a negative one is a gap. Josip's and the shared arm's are measured with the watch seated as the plugin seats it, 4.8
and 3.2 mm lower. The underside is more than 90 degrees from the dial normal.

The constant poses are the rest pose and every third frame of the idles, aiming, walking, running and sprinting of a
rifle, a pistol and the machete, and of the watch hold. They size the strap: `strap.py` pushes its inner face out
by the worst depth, at most 1.5 mm. Before is the strap fitted to the rest skin, after the strap pushed out.

| Arm | Constant poses | Sinking before | Sinking after | Worst before | Worst after | Worst on the underside before | Worst on the underside after |
|---|---|---|---|---|---|---|---|
"""
for row in rows:
    old, new = before[row["name"]], after[row["name"]]
    MOTION += "| %s | %d | %d | %d | %s | %s | %s | %s |\n" % (
        row["name"], new["poses"], old["sinking_poses"], new["sinking_poses"],
        *("%.1f mm at %+d deg, %s" % (d["worst_mm"], d["worst_at_deg"], d["worst_pose"]) for d in (old, new)),
        *("%.1f mm at %+d deg, %s" % (d["underside_mm"], d["underside_at_deg"], d["underside_pose"]) for d in (old, new)))
MOTION += """
The extreme clips, which do not size the strap: every other first-person clip of those weapons (fidgets, reloads, jams,
draws, holsters, jumps, slides, slashes).

| Arm | Clip poses | Sinking before | Sinking after | Worst before | Worst after |
|---|---|---|---|---|---|
"""
for row in rows:
    old, new = before[row["name"]]["extreme"], after[row["name"]]["extreme"]
    MOTION += "| %s | %d | %d | %d | %s | %s |\n" % (
        row["name"], new["poses"], old["sinking_poses"], new["sinking_poses"],
        *("%.1f mm at %+d deg, %s" % (d["worst_mm"], d["worst_at_deg"], d["worst_pose"]) for d in (old, new)))
with open(MARKDOWN, "w") as handle:
    handle.write(HEADER + "\n".join(table) + "\n" + MOTION)
print("fit: %d arms" % len(rows))
