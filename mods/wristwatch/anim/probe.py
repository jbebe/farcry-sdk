"""What the stock right hand and left hand do in each stock bank, measured against the stock held watch.

    blender -b --python probe.py -- <avatar.fc2model> <stock.fc2model> <worn.fc2model> <out.json>
"""
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from stage import *  # noqa: F401,F403

AVATAR, STOCK, WORN, OUT = sys.argv[sys.argv.index("--") + 1:]
BANKS = ["draw_+000fw_watch_i1", "draw_+000fw_watchbedroll_i1", "holster_+000fw_watch_i1", "idle_+000fw_watch_i1",
         "rotate_+000fw_watchbedroll_i1", "transitionccw_+000fw_watch_i1", "transitioncw_+000fw_watch_i1",
         "agree_+000fw_watchbedroll_i1"]
MOUNT = os.path.join(HERE, "..", "model", "mount.json")
FOLDER = "graphics/characters/_common/animations/equipment/equipped_gadget/watch/"
stage = Stage(AVATAR, STOCK, WORN, MOUNT, FOLDER)
eye_inv = None
report = {}
for bank in BANKS:
    last = stage.stock_bank(bank)
    rows = []
    for f in range(last + 1):
        stage.frame(f)
        eye = stage.eye.matrix_world
        case = stage.case_stock
        cf = stage.case_frame(case)
        groups, trees, _verts = stage.arm_points()
        row = {"f": f}
        row["L_hand_cam_mm"] = [round(1000 * c, 1) for c in (eye.inverted() @ stage.world_point("L Hand"))]
        row["watch_cam_mm"] = [round(1000 * c, 1) for c in (eye.inverted() @ cf.translation)]
        row["R_hand_watch_mm"] = [round(1000 * c, 1) for c in (cf.inverted() @ stage.world_point("R Hand"))]
        row["R_hand_view"] = [round(c, 2) for c in stage.view(stage.world_point("R Hand"))]
        row["R_hand_cam_mm"] = [round(1000 * c, 1) for c in (eye.inverted() @ stage.world_point("R Hand"))]
        digits = {}
        for name in ("Thumb03", "Index03", "Middle03", "Ring03", "Pinky03"):
            pts = groups.get("R " + name)
            if pts:
                digits[name] = round(1000 * gap(cf, case, pts)[0], 1)
        row["R_digit_gap_mm"] = digits
        row["R_min_gap_mm"] = round(1000 * gap(cf, case, [v for g, vs in groups.items() if g.startswith("R ") for v in vs][::4])[0], 1)
        rows.append(row)
    report[bank] = rows
    print(bank, last + 1, "frames")
    for row in (rows[0], rows[len(rows) // 2], rows[-1]):
        print("  f%02d L_hand_cam %s watch_cam %s R_hand_watch %s view %s mingap %s digits %s" % (
            row["f"], row["L_hand_cam_mm"], row["watch_cam_mm"], row["R_hand_watch_mm"], row["R_hand_view"],
            row["R_min_gap_mm"], row["R_digit_gap_mm"]))
json.dump(report, open(OUT, "w"), indent=1)
print("wrote", OUT)
