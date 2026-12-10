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
# How many frames each bank is shown at, spread over it, and the frames each also shows: the turning bank's
# five, a transition's re-grip, the idle's last and first five, and each bank's hold.
SHOWN = {"draw_+000fw_watch_i1": 8, "draw_+000fw_watchbedroll_i1": 8, "holster_+000fw_watch_i1": 8,
         "idle_+000fw_watch_i1": 4, "rotate_+000fw_watchbedroll_i1": 8, "transitionccw_+000fw_watch_i1": 4,
         "transitioncw_+000fw_watch_i1": 4, "agree_+000fw_watchbedroll_i1": 8}
ALSO = {"rotate_+000fw_watchbedroll_i1": (0, 6, 13, 19, 26), "transitioncw_+000fw_watch_i1": (16,),
        "idle_+000fw_watch_i1": (0, 1, 2, 3, 4, -5, -4, -3, -2, -1, 90),
        "draw_+000fw_watch_i1": (-1,), "draw_+000fw_watchbedroll_i1": (-1,)}
DIGITS = ("Thumb", "Index", "Middle")
# How deep under a surface a point is still taken for inside it, in metres.
SKIN = 0.02


def depth(tree, points):
    """The deepest any of the points sits under the mesh's surface, in millimetres."""
    worst = 0.0
    for p in points:
        at, normal, _i, distance = tree.find_nearest(p, SKIN)
        if at is not None and (p - at).dot(normal) < 0:
            worst = max(worst, distance)
    return worst * 1000


def short(bank):
    return bank.split("_")[0] + "_" + bank.split("_")[2]


def measure():
    """Where the left arm meets the right hand, each digit's gap to the worn case, and where the right thumb
    and index cut into the worn watch."""
    overlaps, gaps, into_watch, trees, verts = stage.measure_arm(DIGITS)
    return {"overlaps": overlaps,
            "right_in_left_mm": max(depth(trees[p], verts["right"][::3]) for p in ("left hand", "left forearm")),
            "left_in_right_mm": depth(trees["right"], verts["left hand"][::3] + verts["left forearm"][::3]),
            "into_watch": into_watch, "gap_mm": gaps}


os.makedirs(OUT, exist_ok=True)
stage = Stage(BAKED, STOCK, WORN, MOUNT, FOLDER)
stage.light()
log = {"banks": {}}
stage.hide_stock_watch()
for bank in BANKS:
    path = stage.bank(bank)
    import_mab.load(stage.pack, path, stage.arm)
    last = timing(clip_for(stage.pack.clip(path), stage.pack.rig()))[0]
    count = min(SHOWN[bank], last + 1)
    frames = {round(i * last / (count - 1)) for i in range(count)} | {f % (last + 1) for f in ALSO.get(bank, (0,))}
    log["banks"][bank] = {}
    for f in sorted(frames):
        stage.frame(f)
        stage.place_worn()
        log["banks"][bank][f] = measure()
        stage.render(os.path.join(OUT, "%s_f%03d.png" % (short(bank), f)))
    print(bank, [(f, e["overlaps"], e["into_watch"], {d: round(g, 1) for d, g in e["gap_mm"].items()})
                 for f, e in log["banks"][bank].items()])
json.dump(log, open(os.path.join(OUT, "review.json"), "w"), indent=1, default=float)
