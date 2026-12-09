"""Check renders of the built watch: a pack exported back from the built .xbg (a round trip), put on an
arm at the mount mount.json holds, seen close and from the player's eye. The dial centre is also
carried through Blender's own bone chain and compared with where the study put it.

    blender -b --python render.py -- <watch.fc2model> <mount.json> <strap.json> <out folder> <name>=<arm.fc2model> ...
"""
import json
import math
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "..", "tools", "BlenderFC2", "tests"))
# Importing it puts the add-on on the path and evicts an installed copy.
from _corpus import PACKAGE_ROOT  # noqa: F401

import bpy
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree

from addon import convert, import_xbg

sys.path.insert(0, HERE)
from arm import WATCH_BONE, WORN

WATCH, MOUNT, STRAP, OUT, *ARMS = sys.argv[sys.argv.index("--") + 1:]
# The minute the hands are set to, and where the camera stands, in metres from the watch.
HOUR, MINUTE = 10, 10


def look(camera, eye, target, up):
    camera.location = eye
    forward = (Vector(target) - Vector(eye)).normalized()
    right = forward.cross(Vector(up)).normalized()
    true_up = right.cross(forward).normalized()
    camera.rotation_euler = Matrix((right, true_up, -forward)).transposed().to_euler()


def camera_at(name, **lens):
    data = bpy.data.cameras.new(name)
    if "fov" in lens:
        data.sensor_fit = "HORIZONTAL"
        data.angle = math.radians(lens["fov"])
    else:
        data.lens = lens["lens"]
    data.clip_start, data.clip_end = 0.005, 50
    obj = bpy.data.objects.new(name, data)
    bpy.context.scene.collection.objects.link(obj)
    return obj


def stage():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.resolution_x, scene.render.resolution_y = 1280, 720
    for engine in ("BLENDER_EEVEE", "BLENDER_EEVEE_NEXT", "CYCLES"):
        try:
            scene.render.engine = engine
            break
        except TypeError:
            continue
    scene.view_settings.view_transform = "Standard"
    world = bpy.data.worlds.new("w")
    world.use_nodes = True
    background = world.node_tree.nodes["Background"]
    background.inputs[0].default_value = (0.42, 0.44, 0.47, 1)
    background.inputs[1].default_value = 1.0
    scene.world = world
    for name, energy, angles in (("sun", 3.5, (50, 0, 30)), ("fill", 1.2, (70, 0, -140))):
        light = bpy.data.lights.new(name, "SUN")
        light.energy = energy
        obj = bpy.data.objects.new(name, light)
        obj.rotation_euler = [math.radians(a) for a in angles]
        scene.collection.objects.link(obj)
    return scene


def set_time(armature):
    for bone, degrees in (("ArrowHours", (HOUR % 12) * 30 + MINUTE * 0.5), ("ArrowMinutes", MINUTE * 6)):
        pose = armature.pose.bones[bone]
        head = pose.bone.head_local.copy()
        turn = Matrix.Translation(head) @ Matrix.Rotation(math.radians(degrees), 4, Vector((0, 1, 0))) @ Matrix.Translation(-head)
        pose.matrix = turn @ pose.bone.matrix_local
    bpy.context.view_layer.update()


mount = json.load(open(MOUNT))["bones"][WATCH_BONE]
study = json.load(open(STRAP))["placement"]
log = []
os.makedirs(OUT, exist_ok=True)
for item in ARMS:
    name, path = item.split("=", 1)
    scene = stage()
    arm = import_xbg.load(path, lod=0)
    watch = import_xbg.load(WATCH, lod=0)
    for part in watch["parts"]:
        for material in part.data.materials:
            if material is not None and hasattr(material, "surface_render_method"):
                material.surface_render_method = "DITHERED"
    set_time(watch["armature"])

    armature = arm["armature"]
    bone = armature.data.bones[WATCH_BONE]
    bind = armature.matrix_world @ convert.node_frame(bone.matrix_local)
    placed = bind @ Matrix(mount["mount"])
    watch["armature"].matrix_world = placed
    bpy.context.view_layer.update()

    # The dial's centre through Blender's chain against where the study put it.
    pivot = Vector(json.load(open(MOUNT))["bones"][WATCH_BONE]["self_check"]["dial_centre_in_watch"])
    study_dial = Matrix(study) @ pivot
    log.append("%s: dial centre %.3f mm from the study's, bone bind %.2e from mount.json's" % (
        name, ((placed @ pivot) - study_dial).length * 1000,
        max(abs(a - b) for ra, rb in zip(bind, mount["bone_bind_in_model"]) for a, b in zip(ra, rb))))

    # The arm's axes, as the strap was fitted to them.
    wrist = armature.matrix_world @ armature.data.bones["L Hand"].head_local
    elbow = armature.matrix_world @ armature.data.bones["L Forearm"].head_local
    along = (wrist - elbow).normalized()
    back = Vector((0, -1, 0))
    normal = (back - along * back.dot(along)).normalized()
    pinky = (armature.matrix_world @ armature.data.bones["L Pinky01"].head_local
             - armature.matrix_world @ armature.data.bones["L Thumb01"].head_local)
    across = along.cross(normal)
    pinky_side = across if pinky.dot(across) > 0 else -across
    outward = normal * WORN
    target = placed.translation + outward * 0.009

    close = camera_at("close", lens=50)
    look(close, target + outward * 0.20 + pinky_side * 0.07 - along * 0.09, target, along)
    eye = camera_at("eye", fov=75)
    look(eye, wrist - along * 0.14 + outward * 0.20, wrist + along * 0.04, along)
    views = [("close", close), ("eye", eye)]
    # The arm seen from the opposite side, from the thumb and from the little finger.
    for view, way in (("opposite", -outward), ("thumb", -pinky_side), ("pinky", pinky_side)):
        camera = camera_at(view, lens=50)
        look(camera, target + way * 0.17 - along * 0.03, target, along)
        views.append((view, camera))
    for view, camera in views:
        scene.camera = camera
        scene.render.filepath = os.path.join(OUT, "%s_%s.png" % (name.lower().replace(" ", ""), view))
        bpy.ops.render.render(write_still=True)

with open(os.path.join(OUT, "render.log"), "w") as handle:
    handle.write("\n".join(log) + "\n")
print("\n".join(log))
