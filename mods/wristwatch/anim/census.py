"""Which bones each of the stock watch banks keys, at what rate and length, and its tag records: the
look before the arms are remade.

    blender -b --python census.py -- <stock.fc2model> [<out.json>]
"""
import json
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "..", "tools",
                                "BlenderFC2", "tests"))
from _corpus import PACKAGE_ROOT  # noqa: F401, E402

from addon.import_mab import clip_for  # noqa: E402
from addon.pack import Pack, stem, timing  # noqa: E402

ARGS = sys.argv[sys.argv.index("--") + 1:]
pack = Pack.load(ARGS[0])
names = {b["id"]: b["name"] for b in pack.rig(actor=True)["bones"]}
report = {}
for clip in pack.clips:
    bank = pack.clip(clip["path"])
    mine = clip_for(bank, pack.rig(actor=True))
    last, rate = timing(mine)
    constant = {names[e["bone"]] for e in mine.get("constant_rotations") or ()}
    keyed = {names[e["bone"]] for e in mine.get("keyframe_rotations") or ()}
    moved = {names[e["bone"]] for e in mine.get("animated_translations") or ()}
    still_t = {names[e["bone"]] for e in mine.get("constant_translations") or ()}
    report[stem(clip["path"])] = {
        "frames": last + 1, "rate": rate, "clips_in_bank": len(bank["clips"]),
        "keyed_rotation": sorted(keyed), "constant_rotation": sorted(constant),
        "animated_translation": sorted(moved), "constant_translation": sorted(still_t),
        "tags": [(p["name"], p.get("bone"), bool(p.get("reference")), p["clip"]) for p in bank.get("participants") or ()],
        "keys": sorted(set(mine)),
    }
for name, r in report.items():
    print(name, r["frames"], "frames", r["rate"], "Hz", "clips", r["clips_in_bank"])
    print("  keyed:", ", ".join(r["keyed_rotation"]))
    print("  const:", ", ".join(r["constant_rotation"]))
    print("  trans:", r["animated_translation"], r["constant_translation"])
    print("  tags:", r["tags"])
if len(ARGS) > 1:
    json.dump(report, open(ARGS[1], "w"), indent=1)
