"""The worn watch as a model: the stock watch's five parts scaled about its root with their nodes and
bones, and the strap added as a part of its own on a node and bone of its own, both at the watch's
origin, so the strap follows the case. Written as a copy of the stock watch's pack, at the new paths.
The origin and axes stay the stock watch's, whose dial faces -y.

    python model.py <watch.fc2model> <strap.json> <strap material game path> <out.fc2model> <nodes.json>
"""
import json
import math
import sys
import zipfile
import zlib

SOURCE, STRAP, MATERIAL, TARGET, NODES = sys.argv[1:6]
MODEL = "graphics/objects/equipment/wristwatch/wristwatch.xbg"
RIG = "graphics/objects/equipment/wristwatch/wristwatch_ref.skeleton"
PART, NODE = "STRAP_LOD0", "Strap"
LOD_METRIC = 15
CLUSTER_FLAGS = 3018
PALETTE_SLOTS = 48
NO_BONE = 65535
# Stock-watch z below which the frame's hang loop lies; the case and its lug stay above it.
HOOK_Z = -0.06
# The second UV set of a part that has none: the constant retail parts without one carry.
BLANK_UV1 = [-1.0000305, 2.0000305]


def sub(a, b):
    return [x - y for x, y in zip(a, b)]


def cross(a, b):
    return [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]]


def length(a):
    return math.sqrt(sum(x * x for x in a))


def unit(a):
    size = length(a) or 1.0
    return [x / size for x in a]


def enclosing(first, second):
    """The smallest sphere holding two spheres, as centre + [radius]."""
    (c1, r1), (c2, r2) = (first[:3], first[3]), (second[:3], second[3])
    gap = length(sub(c2, c1))
    if gap + r2 <= r1:
        return first
    if gap + r1 <= r2:
        return second
    radius = (gap + r1 + r2) / 2
    shift = (radius - r1) / gap
    return [a + (b - a) * shift for a, b in zip(c1, c2)] + [radius]


with zipfile.ZipFile(SOURCE) as pack:
    files = {name: pack.read(name) for name in pack.namelist()}
mesh = json.loads(files["model/mesh.json"])
rig = json.loads(files["model/rig.json"])
strap = json.loads(open(STRAP).read())
scale = strap["scale"]

def drop_hang_loop(geometry):
    """Removes the frame's D-shaped hang loop: the connected piece, welded by position, that reaches below HOOK_Z."""
    points, faces = geometry["positions"], geometry["indices"]
    place = {}
    welded = [place.setdefault(tuple(round(points[3 * i + k], 5) for k in range(3)), len(place))
              for i in range(geometry["vertex_count"])]
    root = list(range(len(place)))

    def find(a):
        while root[a] != a:
            root[a] = root[root[a]]
            a = root[a]
        return a

    for i in range(0, len(faces), 3):
        root[find(welded[faces[i]])] = find(welded[faces[i + 1]])
        root[find(welded[faces[i + 1]])] = find(welded[faces[i + 2]])
    low = {find(welded[i]) for i in range(geometry["vertex_count"]) if points[3 * i + 2] < HOOK_Z}
    kept = [faces[i:i + 3] for i in range(0, len(faces), 3) if find(welded[faces[i]]) not in low]
    used = sorted({v for face in kept for v in face})
    renumber = {old: new for new, old in enumerate(used)}
    for key, width in (("positions", 3), ("uvs", 2), ("uvs1", 2), ("normals", 3), ("tangents", 3),
                       ("binormals", 3), ("colours", 4)):
        old = geometry[key]
        geometry[key] = [old[width * v + k] for v in used for k in range(width)]
    geometry["indices"] = [renumber[v] for face in kept for v in face]
    geometry["vertex_count"] = len(used)


# The stock parts and nodes at the watch's size, about its root.
frame_cluster = [g for g in mesh["lods"][0]["geometry"]
                 if mesh["parts"][g["part"]]["name"] == "FRAME_LOD0" and g["cluster"] == 2][0]
drop_hang_loop(frame_cluster)
for node in mesh["nodes"]:
    node["translation"] = [c * scale for c in node["translation"]]
for part in mesh["parts"]:
    part["bounds"] = [c * scale for c in part["bounds"]]
for lod in mesh["lods"]:
    for geometry in lod["geometry"]:
        geometry["positions"] = [c * scale for c in geometry["positions"]]
mesh["box"] = [c * scale for c in mesh["box"]]
mesh["sphere"] = [c * scale for c in mesh["sphere"]]
for bone in rig["bones"]:
    bone["local_offset"] = [c * scale for c in bone["local_offset"]]
    bone["length"] *= scale

# The strap, in the watch's frame: the arm's world frame put through the placement's inverse, which
# is rigid because the scale is already in the mesh.
placement = strap["placement"]
rotation = [row[:3] for row in placement[:3]]
origin = [row[3] for row in placement[:3]]
points = [[sum(rotation[r][c] * (p[r] - origin[r]) for r in range(3)) for c in range(3)] for p in strap["positions"]]
count = len(points)
triangles = [t for t in strap["triangles"]]

# Face normals wind counter-clockwise; each vertex takes the area-weighted sum over every vertex at
# its place, so a UV seam does not show as an edge.
face_sum = {}
for a, b, c in triangles:
    normal = cross(sub(points[b], points[a]), sub(points[c], points[a]))
    for v in (a, b, c):
        key = tuple(round(x, 7) for x in points[v])
        face_sum[key] = [s + n for s, n in zip(face_sum.get(key, [0.0, 0.0, 0.0]), normal)]
normals = [unit(face_sum[tuple(round(x, 7) for x in p)]) for p in points]

# The tangent frame follows the UVs: tangent along u, binormal along v.
uvs = strap["uvs"]
tangent, binormal = [[0.0] * 3 for _ in range(count)], [[0.0] * 3 for _ in range(count)]
for a, b, c in triangles:
    e1, e2 = sub(points[b], points[a]), sub(points[c], points[a])
    du1, dv1 = uvs[b][0] - uvs[a][0], uvs[b][1] - uvs[a][1]
    du2, dv2 = uvs[c][0] - uvs[a][0], uvs[c][1] - uvs[a][1]
    determinant = du1 * dv2 - du2 * dv1
    if abs(determinant) < 1e-12:
        continue
    along_u = [(e1[i] * dv2 - e2[i] * dv1) / determinant for i in range(3)]
    along_v = [(e2[i] * du1 - e1[i] * du2) / determinant for i in range(3)]
    for v in (a, b, c):
        tangent[v] = [x + y for x, y in zip(tangent[v], along_u)]
        binormal[v] = [x + y for x, y in zip(binormal[v], along_v)]
tangent = [unit(t) if length(t) else [1.0, 0.0, 0.0] for t in tangent]
binormal = [unit(b) if length(b) else [0.0, 0.0, 1.0] for b in binormal]

low = [min(p[i] for p in points) for i in range(3)]
high = [max(p[i] for p in points) for i in range(3)]
middle = [(a + b) / 2 for a, b in zip(low, high)]
radius = max(length(sub(p, middle)) for p in points)
bounds = middle + [radius] + low + high

# The strap's material is the one `fc2model add-material` put at the end of the pack's list.
materials = [m.lower() for m in mesh["materials"]]
material_index = materials.index(MATERIAL.replace("/", "\\").lower())

part_index = len(mesh["parts"])
node_index = len(mesh["nodes"])
mesh["parts"].append({"name": PART, "lod_metric": LOD_METRIC, "bounds": bounds, "placement_node": node_index,
                      "clusters": [{"material_index": material_index, "flags": CLUSTER_FLAGS,
                                    "palette": [-1] * PALETTE_SLOTS}]})
mesh["lods"][0]["geometry"].append({
    "buffer": 0, "part": part_index, "cluster": 0, "vertex_count": count,
    "positions": [c for p in points for c in p],
    "uvs": [c for uv in uvs for c in uv],
    "uvs1": ([c for uv in strap["uvs1"] for c in uv] if strap["uvs1"] else BLANK_UV1 * count),
    "normals": [c for n in normals for c in n],
    "tangents": [c for t in tangent for c in t],
    "binormals": [c for b in binormal for c in b],
    "colours": [c for colour in strap["colours"] for c in colour] if strap["colours"] else [1.0] * (count * 4),
    # The file winds clockwise.
    "indices": [v for a, b, c in triangles for v in (c, b, a)]})
mesh["nodes"].append({"name": NODE, "parent": 0, "rotation": [0.0, 0.0, 0.0, 1.0], "translation": [0.0, 0.0, 0.0],
                      "scale": [1, 1, 1], "skin_index": -1, "extent": 0})

box = [min(a, b) for a, b in zip(mesh["box"][:3], low)] + [max(a, b) for a, b in zip(mesh["box"][3:], high)]
mesh["box"] = box
mesh["sphere"] = enclosing(mesh["sphere"], bounds[:4])
for node in mesh["nodes"]:
    node["extent"] = mesh["sphere"][3] ** 2

# The strap's bone goes in ahead of the skeleton's last, Am_Pm, which has no node, so a node and its
# bone share an index.
bones = rig["bones"]
last = bones[-1]
assert last["name"] == "Am_Pm" and len(bones) == node_index + 1
root = bones[0]
new_bone = dict(root, name=NODE, name_hash=zlib.crc32(NODE.encode()), id=node_index, parent=0,
                first_child=NO_BONE, next_sibling=last["id"] + 1, child_to_parent=[0.0, 0.0, 0.0, -1.0],
                local_offset=[0.0, 0.0, 0.0], length=0.0, animated_translation=0)
bones[-2]["next_sibling"] = node_index
last["id"] = node_index + 1
bones.insert(node_index, new_bone)

manifest = json.loads(files["manifest.json"])
manifest["model"] = MODEL
for entry in manifest["entries"]:
    if entry["file"] == "model/mesh.json":
        entry["path"] = MODEL
    elif entry["file"] == "model/rig.json":
        entry["path"] = RIG
files["manifest.json"] = json.dumps(manifest, indent=2).encode()
files["model/mesh.json"] = json.dumps(mesh).encode()
files["model/rig.json"] = json.dumps(rig).encode()
with zipfile.ZipFile(TARGET, "w", zipfile.ZIP_DEFLATED) as pack:
    for name, data in files.items():
        pack.writestr(name, data)

# Each part's node, its box in the node's frame and the node's place, rotations as x, y, z, w, for the
# archetype's descriptor.
names = [n["name"] for n in mesh["nodes"]]
placed = [{"node": names[p["placement_node"]], "low": p["bounds"][4:7], "high": p["bounds"][7:10],
           "translation": mesh["nodes"][p["placement_node"]]["translation"],
           "rotation": mesh["nodes"][p["placement_node"]]["rotation"]} for p in mesh["parts"]]
json.dump({"parts": placed, "box": box}, open(NODES, "w"), indent=1)
print("wristwatch: strap %d vertices, %d triangles; box %s" % (count, len(triangles), [round(c, 4) for c in box]))
