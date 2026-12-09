"""A first-person arm set loaded into Blender with the frame the watch is fitted in: the forearm axis, the
dial normal, the skin shell round the station and the watch's centre in it. Shared by fit.py and clearance.py.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "..", "tools", "BlenderFC2", "tests"))
# Importing it puts the add-on on the path and evicts an installed copy.
from _corpus import PACKAGE_ROOT  # noqa: F401

import bpy
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree

from addon import import_xbg

# The arm the watch is fitted to, and the forearm bone it rides.
BASELINE = "Warren Clyde"
WATCH_BONE = "L D Forearm twist U"
# The side of the wrist the watch is worn on, along the arm's normal: -1 the inside (the palm side), 1 the back.
WORN = -1
# The parts of a bone's name that put it on the arm side.
SIDE_PARTS = ("Forearm", "Hand", "Index", "Middle", "Ring", "Pinky", "Thumb")
# The bins of 5 degrees round the arm that the clearance is measured and the strap pushed out by.
BINS = 72
# The watch's station on the forearm in metres from the wrist, and how far along the forearm from it an
# object counts as reaching it.
STATION = 0.03
REACH = 0.05
# A small object lying wholly within this far of the wrist is wristwear, not the arm's own surface.
WEAR_VERTICES, WEAR_SPAN = 400, 0.06
LIMIT = 0.15


def evaluated(obj):
    depsgraph = bpy.context.evaluated_depsgraph_get()
    mesh = bpy.data.meshes.new_from_object(obj.evaluated_get(depsgraph))
    mesh.transform(obj.matrix_world)
    return mesh


def tree(meshes):
    points, faces = [], []
    for mesh in meshes:
        base = len(points)
        points += [v.co[:] for v in mesh.vertices]
        faces += [[base + i for i in p.vertices] for p in mesh.polygons]
    return BVHTree.FromPolygons(points, faces) if faces else None


def crossings(bvh, origin, direction):
    """Every surface the ray meets, nearest first."""
    found, start = [], Vector(origin)
    while bvh is not None:
        hit = bvh.ray_cast(start, direction, LIMIT)
        if hit[0] is None:
            break
        found.append(hit[0])
        start = hit[0] + direction * 1e-5
    return found


class Arm:
    """The arm set at `path`, in a scene of its own, with the watch's frame measured on its shell at rest."""

    def __init__(self, path):
        bpy.ops.wm.read_factory_settings(use_empty=True)
        self.built = import_xbg.load(path, lod=0, with_textures=False)
        self.armature = self.built["armature"]
        self.heads = {b.name: self.armature.matrix_world @ b.head_local for b in self.armature.data.bones}
        self.wrist = self.heads["L Hand"]
        self.along = (self.wrist - self.heads["L Forearm"]).normalized()
        back = Vector((0, -1, 0))
        self.normal = (back - self.along * back.dot(self.along)).normalized()
        self.across = self.along.cross(self.normal)
        self.station = np.array(self.wrist - self.along * STATION)

        self.meshes = {obj.name.replace("_AVATAR_LOD0", ""): evaluated(obj) for obj in self.built["parts"]}
        self.materials = {obj.name.replace("_AVATAR_LOD0", ""): (obj.data.materials[0].name if obj.data.materials else "")
                          for obj in self.built["parts"]}
        # The objects reaching the station, and which of them are wristwear.
        reach, self.wear = [], []
        for key, mesh in self.meshes.items():
            relative = np.array([v.co[:] for v in mesh.vertices]) - np.array(self.wrist)
            lengthwise = relative @ np.array(self.along)
            radial = np.linalg.norm(relative - np.outer(lengthwise, np.array(self.along)), axis=1)
            inside = radial < 0.12
            at_station = (np.abs(lengthwise + STATION) < REACH) & inside
            if at_station.sum() < 16:
                continue
            span = [float(-lengthwise[inside].max()), float(-lengthwise[inside].min())]
            small = len(mesh.vertices) <= WEAR_VERTICES and max(abs(s) for s in span) <= WEAR_SPAN
            (self.wear if small else reach).append((key, span))
        self.shell_keys = [key for key, _ in reach]
        self.shell = tree([self.meshes[key] for key in self.shell_keys])

        # The watch's centre: the middle of the shell's section at the station.
        relative = np.array([v.co[:] for key in self.shell_keys for v in self.meshes[key].vertices]) - self.station
        lengthwise = relative @ np.array(self.along)
        for half in (0.005, 0.008, 0.012, 0.02, 0.03):
            close = (np.abs(lengthwise) < half) & (np.linalg.norm(relative, axis=1) < 0.12)
            if close.sum() >= 16:
                break
        self.plane = np.stack([relative[close] @ np.array(self.normal), relative[close] @ np.array(self.across)], 1)
        middle = (self.plane.max(0) + self.plane.min(0)) / 2
        self.centre = (Vector(tuple(self.station)) + self.normal * float(middle[0])
                       + self.across * float(middle[1]))

    def from_axis(self, point):
        offset = Vector(point) - self.wrist
        return (offset - self.along * offset.dot(self.along)).length

    def surface_at(self, origin, direction):
        """The shell's innermost and outermost surface along a ray from inside, as radii from the axis."""
        hits = crossings(self.shell, origin, direction)
        return (self.from_axis(hits[0]), self.from_axis(hits[-1])) if hits else (None, None)
