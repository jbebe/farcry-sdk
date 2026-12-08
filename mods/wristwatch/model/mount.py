"""Where the watch's root sits in the left forearm's and the left hand's bone frames, worked out from
the skeleton's own bind pose: each bone's rotation and offset in the pack's rig, chained up to the
pelvis, under the avatar mesh's root node that places the skeleton in the model. The placement is the
one strap.py found in that model's space. Writes mount.json.

    python mount.py <warren.fc2model> <built watch.fc2model> <strap.json> <mount.json>
"""
import json
import math
import sys
import zipfile

ARM, WATCH, STRAP, TARGET = sys.argv[1:5]
FOREARM, HAND = "L D Forearm twist U", "L Hand"
# The dial's centre is the hour hand's pivot.
PIVOT = "ArrowHours"


def identity():
    return [[1.0 if r == c else 0.0 for c in range(4)] for r in range(4)]


def multiply(a, b):
    return [[sum(a[r][k] * b[k][c] for k in range(4)) for c in range(4)] for r in range(4)]


def transform(quaternion, translation):
    """The 4x4 of a rotation given as x, y, z, w and an offset, acting on column vectors."""
    # The file's quaternions are rounded, so scale each to unit length for a matrix that stays a rotation.
    size = math.sqrt(sum(c * c for c in quaternion))
    x, y, z, w = (c / size for c in quaternion)
    return [[1 - 2 * (y * y + z * z), 2 * (x * y - w * z), 2 * (x * z + w * y), translation[0]],
            [2 * (x * y + w * z), 1 - 2 * (x * x + z * z), 2 * (y * z - w * x), translation[1]],
            [2 * (x * z - w * y), 2 * (y * z + w * x), 1 - 2 * (x * x + y * y), translation[2]],
            [0.0, 0.0, 0.0, 1.0]]


def rigid_inverse(m):
    rotation = [[m[c][r] for c in range(3)] for r in range(3)]
    offset = [-sum(rotation[r][c] * m[c][3] for c in range(3)) for r in range(3)]
    return [rotation[r] + [offset[r]] for r in range(3)] + [[0.0, 0.0, 0.0, 1.0]]


def apply(m, point):
    return [sum(m[r][c] * point[c] for c in range(3)) + m[r][3] for r in range(3)]


def quaternion_of(m):
    """x, y, z, w of a rotation matrix, with w not negative."""
    trace = m[0][0] + m[1][1] + m[2][2]
    if trace > 0:
        s = math.sqrt(trace + 1.0) * 2
        q = [(m[2][1] - m[1][2]) / s, (m[0][2] - m[2][0]) / s, (m[1][0] - m[0][1]) / s, 0.25 * s]
    else:
        i = max(range(3), key=lambda k: m[k][k])
        j, k = (i + 1) % 3, (i + 2) % 3
        s = math.sqrt(1.0 + m[i][i] - m[j][j] - m[k][k]) * 2
        q = [0.0, 0.0, 0.0, 0.0]
        q[i] = 0.25 * s
        q[j] = (m[j][i] + m[i][j]) / s
        q[k] = (m[k][i] + m[i][k]) / s
        q[3] = (m[k][j] - m[j][k]) / s
    return [c if q[3] >= 0 else -c for c in q]


def read(path, name):
    with zipfile.ZipFile(path) as pack:
        return json.loads(pack.read(name))


rig = read(ARM, "model/rig.json")["bones"]
nodes = read(ARM, "model/mesh.json")["nodes"]
by_name = {b["name"]: b for b in rig}


def bind(bone):
    """A bone's bind matrix in the skeleton's own space: the pelvis's frame, which no bone is above."""
    chain = identity()
    path = []
    while bone["parent"] < len(rig):
        path.append(bone)
        bone = rig[bone["parent"]]
    path.append(bone)
    for step in reversed(path):
        # The rig stores each bone's rotation as the negated quaternion of the same turn.
        chain = multiply(chain, transform([-c for c in step["child_to_parent"]], step["local_offset"]))
    return chain


# The avatar mesh's root node places the skeleton in the model, where the study measured the watch.
root = nodes[0]
assert root["name"] == "Root" and root["parent"] > len(nodes)
model_from_skeleton = transform(root["rotation"], root["translation"])


def node_world(name):
    index = next(i for i, n in enumerate(nodes) if n["name"] == name)
    chain, path = identity(), []
    while index < len(nodes):
        path.append(nodes[index])
        index = nodes[index]["parent"]
    for node in reversed(path):
        chain = multiply(chain, transform(node["rotation"], node["translation"]))
    return chain


placement = json.load(open(STRAP))["placement"]
watch_rig = {b["name"]: b for b in read(WATCH, "model/rig.json")["bones"]}
dial = watch_rig[PIVOT]["local_offset"]

result = {}
for name in (FOREARM, HAND):
    in_skeleton = bind(by_name[name])
    bone_world = multiply(model_from_skeleton, in_skeleton)
    # The skeleton's chain and the mesh's own nodes are the same bind pose.
    reference = node_world(name)
    drift = max(abs(bone_world[r][c] - reference[r][c]) for r in range(4) for c in range(4))
    mount = multiply(rigid_inverse(bone_world), placement)
    check = apply(bone_world, apply(mount, dial))
    study = apply(placement, dial)
    result[name] = {
        "bone_bind_in_model": bone_world,
        "mount": mount,
        "mount_transposed_row_vectors": [[mount[c][r] for c in range(4)] for r in range(4)],
        "position": [mount[r][3] for r in range(3)],
        "quaternion_xyzw": quaternion_of(mount),
        "self_check": {
            "dial_centre_in_watch": dial,
            "bone_bind_x_mount_x_dial_centre": check,
            "study_dial_centre_in_model": study,
            "difference_mm": 1000 * math.sqrt(sum((a - b) ** 2 for a, b in zip(check, study))),
            "bind_vs_avatar_nodes_max_difference": drift,
        },
    }

output = {
    "conventions": {
        "units": "metres; the watch model is at its worn size, so there is no scale in the mount",
        "handedness": "the engine's own, the one the model files are written in: Z up, and a rotation "
                      "turns column vectors by the quaternion's active rotation",
        "matrix": "4x4, rows listed, acting on column vectors: p_bone = M * p_watch, translation in the "
                  "last column; mount_transposed_row_vectors is the same transform for row vectors "
                  "(p_bone = p_watch * M), translation in the last row",
        "quaternion": "x, y, z, w, the xbg node convention, of the matrix's rotation",
        "meaning": "the watch root's frame in the bone's frame: bind the watch entity to the bone and "
                   "set this as its local transform; the dial faces -y of the watch, 12 o'clock is +z",
        "bind": "a bone's bind matrix is the chain of each bone's child_to_parent (negated, the same "
                "turn) and local_offset in pelvis_ref.skeleton up to Pelvis, under the avatar's Root node",
    },
    "root_node": {"translation": root["translation"], "rotation_xyzw": root["rotation"]},
    "bones": result,
}
with open(TARGET, "w") as handle:
    json.dump(output, handle, indent=1)
for name, entry in result.items():
    print("%s: position %s quaternion %s; self-check %.6f mm, bind drift %.2e" % (
        name, [round(c, 5) for c in entry["position"]], [round(c, 5) for c in entry["quaternion_xyzw"]],
        entry["self_check"]["difference_mm"], entry["self_check"]["bind_vs_avatar_nodes_max_difference"]))
