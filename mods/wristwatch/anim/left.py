"""The left arm: the hold that puts the worn watch's dial before the eye, and how any bank blends to it.

The hold is the study's pose P1, elbow out: the forearm about level across the lower middle of the view,
the back of the wrist to the eye, the dial upright, the hand a loose fist with the wrist flexed.
"""
import math

import numpy as np
from mathutils import Matrix, Quaternion, Vector

from stage import *  # noqa: F401,F403

# The left hand's loose fist, each finger's joint angles in radians, and the wrist's palmar flexion.
FINGER_ANGLES = {"Index": (0.9, 1.25, 0.8), "Middle": (1.0, 1.3, 0.85), "Ring": (1.05, 1.35, 0.85),
                 "Pinky": (1.1, 1.35, 0.85), "Thumb": (0.25, 0.35, 0.45)}
# The least the wrist bends with which the right hand's grip needs next to no lift in the rotate bank:
# 4 degrees lifts it 6 mm, 8 degrees 2 mm.
WRIST = math.radians(8.0)
# Where the dial centre goes in the eye's frame, in metres right of the axis, and how far the clavicle,
# shoulder and elbow may turn from the stock pose before the solve pays for it.
RIGHT_OF_AXIS = 0.02
CLAVICLE_LIMIT = 0.26
LEFT_BONES = ["L " + name for name in ARM] + ["L " + name for name in FINGERS]


class Left:
    def __init__(self, stage):
        self.s = stage
        rest = stage.rest
        arm = stage.arm
        self.rest = rest
        forearm_to_hand = (Vector(rest["L Hand"].translation) - Vector(rest["L Forearm"].translation)).normalized()
        back = Vector((0, -1, 0))
        back = (back - forearm_to_hand * back.dot(forearm_to_hand)).normalized()
        self.palm = -back
        self.hinge = self._local("L Forearm", forearm_to_hand.cross(back))
        self.roll = Vector((0, 1, 0))
        # The wrist bends about an axis square to the forearm's own, so the hand takes no roll relative to
        # the forearm, whatever the rest pose's offset between their bones.
        offset = rest["L Forearm"].to_3x3().inverted() @ rest["L Hand"].to_3x3()
        across = offset @ self._local("L Hand", forearm_to_hand.cross(self.palm))
        across = (across - self.roll * across.dot(self.roll)).normalized()
        self.wrist = (offset.inverted() @ across).normalized()
        self.kt = rest["L Forearm"].inverted() @ rest[TWIST]
        if stage.twist_parent != "L Forearm":
            raise ValueError("the twist bone hangs off %s, not the forearm" % stage.twist_parent)
        self.fingers = {}
        for name in FINGERS:
            bone = arm.data.bones["L " + name]
            along = (Vector(bone.tail_local) - Vector(bone.head_local)).normalized()
            self.fingers[name] = self._local("L " + name, along.cross(self.palm))

    def _local(self, bone, axis):
        return (self.rest[bone].to_3x3().inverted() @ Vector(axis)).normalized()

    def fingers_basis(self):
        """The loose fist: each left finger bone's basis quaternion."""
        basis = {}
        for finger, angles in FINGER_ANGLES.items():
            for joint, angle in enumerate(angles, start=1):
                name = "%s0%d" % (finger, joint)
                basis[name] = Matrix.Rotation(angle, 3, self.fingers[name]).to_quaternion()
        return basis

    def fk(self, spine, p):
        """The clavicle, upper arm and forearm pose matrices (armature space) for parameters p."""
        rest = self.rest
        c, u, h, r = p[:3], p[3:6], p[6], p[7]
        clavicle = spine @ rest["Spine2"].inverted() @ rest["L Clavicle"] @ rotvec_to_matrix(c).to_4x4()
        upper = clavicle @ rest["L Clavicle"].inverted() @ rest["L UpperArm"] @ rotvec_to_matrix(u).to_4x4()
        forearm = (upper @ rest["L UpperArm"].inverted() @ rest["L Forearm"]
                   @ Matrix.Rotation(h, 4, self.hinge) @ Matrix.Rotation(r, 4, self.roll))
        return clavicle, upper, forearm

    def watch_frame(self, forearm):
        """The worn watch root's world matrix with the forearm posed as given."""
        twist = forearm @ self.rest["L Forearm"].inverted() @ self.rest[TWIST]
        return self.s.arm.matrix_world @ convert.node_frame(twist) @ self.s.mount

    def solve(self, spine, eye, start, depth, loose=0.25):
        """Parameters putting the dial's centre `depth` in front of the eye, facing it, 12 up."""
        goal = eye @ Vector((RIGHT_OF_AXIS, 0.0, -depth))
        # The watch's x, y, z as columns in the eye's frame: x right, y away (the dial faces -y), z up the view.
        axes = Matrix((Vector((1, 0, 0)), Vector((0, 0, -1)), Vector((0, 1, 0)))).transposed()
        wanted = eye.to_3x3() @ axes
        rng = np.random.default_rng(7)
        dial = self.s.dial

        def residual(p):
            _c, _u, forearm = self.fk(spine, p)
            frame = self.watch_frame(forearm)
            turn = matrix_to_rotvec(wanted.transposed() @ frame.to_3x3().normalized())
            at = (frame @ dial) - goal
            return np.array([at.x * 40, at.y * 40, at.z * 40, 12 * turn[0], 6 * turn[1], 12 * turn[2],
                             loose * (p[3] - start[0]), loose * (p[4] - start[1]), loose * (p[5] - start[2]),
                             0.4 * p[0], 0.4 * p[1], 0.4 * p[2], 0.3 * (p[6] - 2.0)])

        lo = np.r_[[-CLAVICLE_LIMIT] * 3, [-3.0] * 3, 0.1, -math.pi / 2]
        hi = np.r_[[CLAVICLE_LIMIT] * 3, [3.0] * 3, math.radians(145), math.pi / 2]
        best = None
        starts = [np.r_[0, 0, 0, start, 1.5, 0.0]]
        for _ in range(14):
            starts.append(np.r_[0, 0, 0, start + rng.normal(0, 0.9, 3), rng.uniform(0.6, 2.4), rng.uniform(-1.4, 1.4)])
        for x0 in starts:
            x, cost = lm(residual, np.clip(x0, lo, hi), lo, hi, iters=80)
            if best is None or cost < best[1]:
                best = (x, cost)
        return best[0], best[1]

    def basis(self, p, wrist=None):
        """The pose bones' basis quaternions for parameters p, with the wrist and the loose fist."""
        out = {"L Clavicle": rotvec_to_matrix(p[:3]).to_quaternion(),
               "L UpperArm": rotvec_to_matrix(p[3:6]).to_quaternion(),
               "L Forearm": (Matrix.Rotation(p[6], 3, self.hinge) @ Matrix.Rotation(p[7], 3, self.roll)).to_quaternion(),
               "L Hand": Matrix.Rotation(WRIST if wrist is None else wrist, 3, self.wrist).to_quaternion()}
        for name, q in self.fingers_basis().items():
            out["L " + name] = q
        return out

    def hand_vs_forearm(self, forearm, hand):
        """The hand's turn from its rest against the forearm's, from their posed bone matrices: the roll about
        the forearm's own axis and the bend away from it, in degrees."""
        rest = self.rest["L Forearm"].to_3x3().inverted() @ self.rest["L Hand"].to_3x3()
        turn = (forearm.to_3x3().inverted() @ hand.to_3x3() @ rest.inverted()).to_quaternion()
        twist = 2.0 * math.atan2(turn.y, turn.w)
        swing = turn @ Quaternion((0, 1, 0), twist).inverted()
        return math.degrees(twist), math.degrees(swing.angle)