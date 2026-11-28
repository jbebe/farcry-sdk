"""A picture of the sheet held, as the game's camera sees it at an 87 degree field of view on a 16:9 screen,
for checking hold.py without the game: the pack's sheet and arms posed by one of its banks at one frame,
drawn with the sheet's own picture, and the 4:3 screen's edges marked; the view level, or looking down as
far as asked; with --folded, the panels stacked as the plugin stacks them, the middle one in front.

    blender -b --python preview_hold.py -- <held.fc2model> <sheet.png> <bank part> <frame> <out.png> [down]
        [--folded]
"""
import math
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tools", "BlenderFC2",
                                "tests"))
from _corpus import PACKAGE_ROOT  # noqa: F401

import bpy
from mathutils import Matrix, Vector

from addon import convert, import_mab, import_xbg
from addon.import_mab import FIRST_FRAME
from addon.pack import Pack

argv = sys.argv[sys.argv.index("--") + 1:]
FOLDED = "--folded" in argv
argv = [a for a in argv if a != "--folded"]
SOURCE, PICTURE, BANK, FRAME, OUT = argv[0], argv[1], argv[2], int(argv[3]), argv[4]
# How far down the view looks, in degrees; the plugin keeps the hold level, so the sheet stays put meanwhile.
LOOK_DOWN = float(argv[5]) if len(argv) > 5 else 0.0
# The game's field of view is the width of a 4:3 screen; a wider one sees further to the sides.
FOV, WIDTH, HEIGHT = 87.0, 1920, 1080
FOUR_THREE = HEIGHT * 4 // 3
# The panels by fold.cpp's index, row from the bottom times three plus column from the left, and how far
# behind one another they stack.
PANELS = ["PanelBL", "PanelB", "PanelBR", "PanelL", "PanelC", "PanelR", "PanelTL", "PanelT", "PanelTR"]
GAP = 0.0025
# How the sheets behind the top one lie, by their place behind it: across, up, metres, and turned, radians; as
# fold.cpp's kMess.
MESS = [(0.002, -0.001, 0.004), (0.009, -0.004, 0.0436), (-0.002, 0.002, -0.006), (0.001, 0.003, 0.008),
        (-0.006, 0.011, -0.0524), (0.003, -0.002, 0.005), (0.004, 0.008, 0.0262), (-0.002, -0.003, -0.007)]
# Each bend's sheet by its place in the stack, 0 the shown one, and its edge, bottom or top; as fold.cpp's
# kBends. Open, they are hidden.
BEND_PLACES = {"BendB1": (0, -1), "BendT1": (1, 1), "BendB2": (2, -1), "BendT2": (3, 1)}


def node(obj, name):
    return obj.matrix_world @ convert.node_frame(obj.pose.bones[name].matrix)


def stack(model, parts, shown=PANELS.index("PanelC")):
    """Each panel's paper squared on the root as fold.cpp stacks the panels, moved itself, since a pose bone
    may not take a translation, and the render evaluates the bank again."""
    root_name = model.pose.bones[0].name
    corner = (model.matrix_world @ convert.node_frame(model.data.bones[root_name].matrix_local)).inverted() @ \
        model.matrix_world @ convert.node_frame(model.data.bones["UpperLeftCorner"].matrix_local)
    half = -corner.translation.x / 3
    root = node(model, root_name)
    placed = {part.name.split("_")[0]: (part, node(model, part.name.split("_")[0]).inverted() @ part.matrix_world)
              for part in parts}
    behind = 0
    places = {}
    for index, name in enumerate(PANELS):
        across, up, turn = (0.0, 0.0, 0.0) if index == shown else MESS[behind]
        behind += index != shown
        depth = -GAP * behind if index != shown else 0.0
        lie = Matrix.Translation((across, up, depth)) @ Matrix.Rotation(turn, 4, "Z")
        places[behind if index != shown else 0] = lie
        part, relative = placed[name]
        part.parent = None
        part.matrix_world = root @ lie @ Matrix.Translation((-(index % 3 - 1) * half, -(index // 3 - 1) * half, 0.0)) \
            @ relative
    for name, (place, edge) in BEND_PLACES.items():
        part, relative = placed[name]
        part.parent = None
        part.matrix_world = root @ places[place] @ Matrix.Translation((0.0, edge * half, 0.0)) \
            @ Matrix.Rotation(math.pi if edge > 0 else 0.0, 4, "Z") @ relative
    model.animation_data.action = None


pack = Pack.load(SOURCE)
bpy.ops.wm.read_factory_settings(use_empty=True)
built = import_xbg.build(pack, "sheet", lod=0, with_textures=True)
model, body = built["armature"], built["actor"]["armature"]
import_mab.load(pack, next(c["path"] for c in pack.clips if BANK in c["path"]), model, actor=built["actor"])
scene = bpy.context.scene
scene.frame_set(FRAME + FIRST_FRAME)
if FOLDED:
    stack(model, built["parts"])
for part in built["parts"]:
    part.hide_render = part.name.startswith("Bend") and not FOLDED

picture = bpy.data.images.load(PICTURE)
for part in built["parts"]:
    for slot in part.material_slots:
        for tree_node in slot.material.node_tree.nodes if slot.material and slot.material.use_nodes else []:
            if tree_node.type == "TEX_IMAGE":
                tree_node.image = picture

eye = body.matrix_world @ convert.node_frame(body.pose.bones["Camera"].matrix)
camera = bpy.data.objects.new("camera", bpy.data.cameras.new("camera"))
scene.collection.objects.link(camera)
camera.matrix_world = eye @ Matrix.Rotation(-math.radians(LOOK_DOWN), 4, "X") @ Matrix.Rotation(math.pi / 2, 4, "X")
camera.data.sensor_fit = "HORIZONTAL"
camera.data.angle = 2 * math.atan(math.tan(math.radians(FOV) / 2) * (WIDTH / HEIGHT) / (4 / 3))
camera.data.clip_start = 0.02
scene.camera = camera
scene.render.engine = "BLENDER_WORKBENCH"
scene.display.shading.light = "STUDIO"
scene.display.shading.color_type = "TEXTURE"
# The game draws only the side a face looks to.
scene.display.shading.show_backface_culling = True
scene.display.shading.background_type = "VIEWPORT"
scene.display.shading.background_color = (0.45, 0.55, 0.65)
scene.render.resolution_x, scene.render.resolution_y = WIDTH, HEIGHT
scene.render.filepath = OUT
bpy.ops.render.render(write_still=True)

image = bpy.data.images.load(OUT)
pixels = list(image.pixels)
for x in ((WIDTH - FOUR_THREE) // 2, (WIDTH + FOUR_THREE) // 2):
    for y in range(HEIGHT):
        for dx in (0, 1):
            i = (y * WIDTH + x + dx) * 4
            pixels[i:i + 4] = [1.0, 0.85, 0.0, 1.0]
image.pixels = pixels
image.save_render(OUT)
print("preview written", OUT)
