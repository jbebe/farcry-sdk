"""The right arm: the stock hand's place against the held watch carried onto the worn one, the grip
shrunk to its bezel, the hand lifted off the left arm by the least that clears it.
"""
import math

import numpy as np
from mathutils import Matrix, Quaternion, Vector

from stage import *  # noqa: F401,F403

DIGITS = ("Thumb", "Index")
# The stock hand follows the worn watch fully while a digit is within NEAR of the stock case, not at
# all from FAR on, in metres.
NEAR, FAR = 0.04, 0.10
# The most a hand is lifted off the dial to clear the left arm, and the step, in metres.
LIFT_MAX, LIFT_STEP = 0.04, 0.002
RIGHT_BONES = ["R " + name for name in ARM[1:]] + ["R " + name for name in FINGERS]


def smooth(x):
    x = min(1.0, max(0.0, x))
    return x * x * (3 - 2 * x)


def follow_weight(gap):
    """1 near the stock case, 0 far from it."""
    return 1.0 - smooth((gap - NEAR) / (FAR - NEAR))


def plane_of(points):
    """Centre and unit normal of a case's dial, from its vertices."""
    centre = points.mean(axis=0)
    u, s, vt = np.linalg.svd(points - centre)
    return Vector(centre), Vector(vt[2])


class Right:
    def __init__(self, stage):
        self.s = stage
        arm = stage.arm
        rest = self.rest = stage.rest
        for child, parent in (("R Hand", "R Forearm"), ("R Forearm", "R UpperArm"), ("R UpperArm", "R Clavicle")):
            if arm.data.bones[child].parent.name != parent:
                raise ValueError("%s hangs off %s" % (child, arm.data.bones[child].parent.name))
        along = (Vector(rest["R Hand"].translation) - Vector(rest["R Forearm"].translation)).normalized()
        back = Vector((0, -1, 0))
        back = (back - along * back.dot(along)).normalized()
        self.palm = -back
        self.curl, self.spread = {}, {}
        for name in FINGERS:
            bone = arm.data.bones["R " + name]
            bone_along = (Vector(bone.tail_local) - Vector(bone.head_local)).normalized()
            parent = bone.parent.name
            if parent != "R Hand" and parent[2:] not in FINGERS:
                raise ValueError("%s hangs off %s" % (name, parent))
            self.curl[name] = (rest["R " + name].to_3x3().inverted() @ bone_along.cross(self.palm)).normalized()
            self.spread[name] = (rest["R " + name].to_3x3().inverted() @ self.palm).normalized()
        self.length = {n: arm.data.bones["R " + n].length for n in FINGERS}
        cs, ws = stage.case_stock["points"], stage.case_worn["points"]
        self.cs, self.ns = plane_of(cs)
        self.cw, self.nw = plane_of(ws)
        if self.ns.dot(self.nw) < 0:
            self.nw = -self.nw
        radius = lambda pts, c, n: max(((Vector(p) - c) - n * (Vector(p) - c).dot(n)).length for p in pts)
        self.rs, self.rw = radius(cs, self.cs, self.ns), radius(ws, self.cw, self.nw)
        self.scale = self.rw / self.rs

    def map_point(self, p):
        """A point in the stock case's own frame as it lands in the worn one: the dial's plane shrunk
        about its centre, the height off it kept."""
        d = p - self.cs
        height = d.dot(self.ns)
        plane = d - self.ns * height
        return self.cw + plane * self.scale + self.nw * height

    # --- forward kinematics of the arm and a finger, in armature space
    def arm_fk(self, clavicle, x):
        r = self.rest
        upper = clavicle @ r["R Clavicle"].inverted() @ r["R UpperArm"] @ rotvec_to_matrix(x[:3]).to_4x4()
        forearm = upper @ r["R UpperArm"].inverted() @ r["R Forearm"] @ rotvec_to_matrix(x[3:]).to_4x4()
        hand = forearm @ r["R Forearm"].inverted() @ r["R Hand"]
        return upper, forearm, hand

    def solve_arm(self, clavicle, target, stock):
        """Basis quaternions of the upper arm, forearm and hand putting the hand at `target` (armature space)."""
        x0 = np.r_[matrix_to_rotvec(stock["R UpperArm"].to_matrix()), matrix_to_rotvec(stock["R Forearm"].to_matrix())]

        def residual(x):
            _u, _f, hand = self.arm_fk(clavicle, x)
            return np.r_[(hand.translation - target.translation) * 100.0, 0.08 * (x - x0)]

        x, _cost = lm(residual, x0, iters=100)
        _u, _f, hand = self.arm_fk(clavicle, x)
        basis = hand.to_3x3().inverted() @ target.to_3x3()
        return {"R UpperArm": rotvec_to_matrix(x[:3]).to_quaternion(),
                "R Forearm": rotvec_to_matrix(x[3:]).to_quaternion(),
                "R Hand": basis.to_quaternion()}, hand @ basis.to_4x4()

    def digit_chain(self, finger, hand, bases, delta):
        """The finger's tail in armature space with `delta` = (curl 1, curl 2, curl 3, spread 1) added."""
        r = self.rest
        names = ["%s0%d" % (finger, j) for j in (1, 2, 3)]
        matrix, parent = hand, "Hand"
        for j, name in enumerate(names):
            turn = Matrix.Rotation(delta[j], 3, self.curl[name])
            if j == 0:
                turn = Matrix.Rotation(delta[3], 3, self.spread[name]) @ turn
            basis = bases["R " + name].to_matrix() @ turn
            matrix = matrix @ r["R " + parent].inverted() @ r["R " + name] @ basis.to_4x4()
            parent = name
        return matrix @ Vector((0, self.length[names[2]], 0))

    def solve_digit(self, finger, hand, bases, goal):
        """The delta putting the finger's tail at `goal` (armature space), and how far off it lands."""
        def residual(d):
            tail = self.digit_chain(finger, hand, bases, d)
            return np.r_[(tail - goal) * 100.0, 0.03 * d]

        d, _cost = lm(residual, np.zeros(4), iters=60)
        return d, (self.digit_chain(finger, hand, bases, d) - goal).length

    def with_delta(self, finger, bases, d, joints_from=None):
        """The finger's bases with a delta added to each joint."""
        out = {}
        for j in (1, 2, 3):
            name = "%s0%d" % (finger, j)
            turn = Matrix.Rotation(d[j - 1], 3, self.curl[name])
            if j == 1:
                turn = Matrix.Rotation(d[3], 3, self.spread[name]) @ turn
            out["R " + name] = (bases["R " + name].to_matrix() @ turn).to_quaternion()
        return out


