"""Wristwatch.Worn: gadgets.Equipped.Watch lifted out of a decoded entity library and pointed at the worn
watch's model, its descriptor, its graphic component's objects (one per part, the strap among them)
and its skeleton. It keeps only the descriptor, graphic and simple animation components: no gadget,
network, persist or dynamic deploy component; the plugin keeps it out of the player's saved bindings.
Written as the library's fragment in the layer.

    python archetype.py <entitylibrary.xml> <places.json> <layer> <library>
"""
import json
import os
import re
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "..", "scripts"))
from entity_fragments import crc, find_value, fragment_path, object_lines, prototypes, replace_hashed, replace_value, write

library, places_path, layer, world = sys.argv[1:5]
NAME = "Wristwatch.Worn"
# The archetype's name inside its group, which the first part of its name is.
GROUP, SHORT = NAME.split(".", 1)
# The new archetype's id: above every retail id (the most is 5759) and every id the mods claim (to 81305).
ENTITY_ID = 81320
MODEL = r"graphics\objects\equipment\wristwatch\wristwatch.xbg"
SKELETON = r"graphics\objects\equipment\wristwatch\wristwatch_ref.skeleton"
DESCRIPTOR = r"graphics\objects\equipment\wristwatch\wristwatch.xml"
STOCK = "gadgets.Equipped.Watch"
STOCK_SKELETON = r"graphics\objects\equipment\watch\watch_ref.skeleton"
STOCK_DESCRIPTOR = r"graphics\objects\equipment\watch\watch.xml"
# The components that make the stock watch a gadget the game saves and deploys.
DROPPED = ("CGadget", "CGadgetNetworkComponent", "CPersistComponent", "CDynamicDeploadComponent")
places = json.load(open(places_path))
PARTS = places["parts"]


def f(values):
    return ",".join("%g" % v for v in values)


lines = open(library, encoding="utf-8").read().split("\n")
start, end = next((start, end) for name, start, end in prototypes(lines) if name == STOCK)
block = lines[start:end]
for kind in DROPPED:
    first, last, _ = object_lines(block, kind)
    del block[first:last + 1]
text = "\n".join(block)

objects = "\n".join(
    '                  <object index="%d" meshName="%s" boneName="%s" bboxMin="%s" bboxMax="%s" />' % (
        i, p["node"], p["node"], f(p["low"]), f(p["high"])) for i, p in enumerate(PARTS))
bones = "\n".join(
    '                    <bone name="%s" pos="%s" rot="%s" />' % (
        p["node"], f(p["translation"]), f([p["rotation"][3]] + p["rotation"][:3])) for p in PARTS)
descriptor = (
    "<hidDescriptor>\n"
    '                <component class="GraphicComponent" version="2" detail="0">\n'
    f"{objects}\n"
    f'                  <resource fileName="{MODEL}" bboxMin="{f(places["box"][:3])}" bboxMax="{f(places["box"][3:])}" />\n'
    '                  <skeleton name="Watch" pos="0,0,0" rot="1,-0,-0,-0">\n'
    f"{bones}\n"
    "                  </skeleton>\n"
    "                </component>\n"
    "              </hidDescriptor>")
text, count = re.subn(r"<hidDescriptor>.*?</hidDescriptor>", lambda m: descriptor, text, count=1, flags=re.S)
assert count == 1

graphic = re.search(r'( *)<object type="object">\s*<value name="hidIndex".*</object>(?=\s*</object>\s*<object type="CSimpleAnimationComponent")',
                    text, flags=re.S)
indent = graphic.group(1)
replacement = []
for i, p in enumerate(PARTS):
    n = p["node"]
    replacement.append("\n".join([
        f'{indent}<object type="object">',
        f'{indent}  <value name="hidIndex" type="UInt32">{i}</value>',
        f'{indent}  <value name="text_objModel" type="String">{MODEL}</value>',
        f'{indent}  <value name="objModel" type="Hash">{crc(MODEL)}</value>',
        f'{indent}  <value name="hidMeshName" type="String">{n}</value>',
        f'{indent}  <value name="text_hidNodeName" type="String">{n}</value>',
        f'{indent}  <value name="hidNodeName" type="Hash">{crc(n)}</value>',
        f'{indent}  <value name="text_hidNodeNameLOD0" type="String">{n}_LOD0</value>',
        f'{indent}  <value name="hidNodeNameLOD0" type="Hash">{crc(n + "_LOD0")}</value>',
        f'{indent}  <value name="hidDetailObject" type="Bool">False</value>',
        f"{indent}</object>"]))
text = text[:graphic.start()] + "\n".join(replacement) + text[graphic.end():]

text = replace_hashed(text, "fileName", STOCK_DESCRIPTOR, DESCRIPTOR)
text = replace_hashed(text, "fileSkeleton", STOCK_SKELETON, SKELETON)
for name, kind, old, new in [
        ("Name", "String", "Equipped.Watch", SHORT),
        ("hidName", "String", STOCK, NAME),
        ("disEntityId", "Int64", find_value(text, "disEntityId", "Int64"), ENTITY_ID),
        ("hidResourceCount", "UInt32", find_value(text, "hidResourceCount", "UInt32"), len(PARTS) + 1),
        ("sPartName", "String", "watch", "wristwatch")]:
    text = replace_value(text, name, kind, old, new)

write(fragment_path(layer, ("worlds", world, "generated", "entitylibrary.fcb"), NAME), text.split("\n"))
