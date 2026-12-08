"""The baked idle with the right arm's bones left out of the bank, to try the layering with.

    blender -b --python leftonly.py -- <baked.fc2model> <out.fc2model> <bank game path>
"""
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "..", "tools",
                                "BlenderFC2", "tests"))
from _corpus import PACKAGE_ROOT  # noqa: F401

from addon import export_mab
from addon.import_mab import clip_for
from addon.pack import Pack

SOURCE, TARGET, PATH = sys.argv[sys.argv.index("--") + 1:]
SECTIONS = ("constant_rotations", "keyframe_rotations", "constant_translations", "animated_translations")
ARM_BONES = ("Clavicle", "UpperArm", "Forearm", "Hand", "Index", "Middle", "Ring", "Pinky", "Thumb")

pack = Pack.load(SOURCE)
bank = pack.clip(PATH)
clip = clip_for(bank, pack.rig())
names = {bone["id"]: bone["name"] for bone in pack.rig()["bones"]}
dropped = {i for i, name in names.items() if name.startswith("R ") and name[2:].startswith(ARM_BONES)}
for section in SECTIONS:
    clip[section] = [entry for entry in clip.get(section) or () if entry["bone"] not in dropped]
export_mab._changed(clip, export_mab.MOTION)
clip["masks"] = []
pack.replace_clip(PATH, bank)
pack.save(TARGET)
kept = Pack.load(TARGET).clip(PATH)
left = clip_for(kept, pack.rig())
present = {names[e["bone"]] for s in SECTIONS for e in left.get(s) or ()}
print("dropped %d bones; right-arm bones still in the bank: %s" % (
    len(dropped), sorted(n for n in present if n.startswith("R ") and n[2:].startswith(ARM_BONES))))
