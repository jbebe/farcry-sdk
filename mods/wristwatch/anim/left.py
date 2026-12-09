"""The left arm, posed so the worn watch's dial lands on the stock watch's dial in every frame of a stock bank:
its centre on the stock one's, its face square to the same normal, its turn about the face as near the stock
one's as the joints allow. The hand keeps no roll against the forearm, since the watch rides the forearm's
twist bone, and lies open, bent at the wrist to clear the right hand.
"""
import math

import numpy as np
from mathutils import Matrix, Quaternion, Vector

from stage import *  # noqa: F401,F403

# The stock dial's centre in the stock watch's frame; the worn watch is the stock one at half size about its root.
STOCK_DIAL = Vector((0.0, -0.0212, 0.0))
# Residual weights: per millimetre of the dial centre, per degree of the face's tilt and of its turn about
# the face, per degree each joint moves from the stock arm's pose in that frame (the clavicle dearer), and
# per degree it strays from the previous frame's solution moved as the stock arm moves.
POSITION, FACE, TURN = 10.0, 10.0, 0.1
PRIOR = np.r_[[0.1] * 3, [0.03] * 5]
STEADY = 1.0
# The joints' range, in degrees: the clavicle's elevation and protraction either way and its roll about
# itself; the elbow's flexion; the forearm's pronation from the rest's full supination, which no stock bank
# leaves; the upper arm's roll about itself; the wrist's extension, flexion and its deviation to the thumb
# and to the little finger.
CLAVICLE, CLAVICLE_ROLL = 15.0, 10.0
ELBOW = (5.0, 145.0)
PRONATION = 150.0
HUMERAL_ROLL = 70.0
EXTENSION, FLEXION, RADIAL, ULNAR = 70.0, 60.0, 20.0, 35.0
# The open hand: each finger's three joint curls in degrees, slight, as a hand hangs relaxed.
FINGER_CURL = {"Index": (8, 12, 6), "Middle": (10, 14, 8), "Ring": (12, 16, 9), "Pinky": (14, 18, 10),
               "Thumb": (5, 8, 6)}
LEFT_BONES = ["L " + name for name in ARM] + ["L " + name for name in FINGERS]
# The elbow hinges about the forearm bone's -z, which every stock left-arm pose fits exactly.
HINGE = Vector((0.0, 0.0, -1.0))
ALONG = Vector((0.0, 1.0, 0.0))


def penalty(value, low, high):
    return max(0.0, low - value) + max(0.0, value - high)


class Left:
    def __init__(self, stage):
        self.s = stage
        rest = self.rest = stage.rest
        if stage.twist_parent != "L Forearm":
            raise ValueError("the twist bone hangs off %s, not the forearm" % stage.twist_parent)
        head = lambda name: Vector(rest[name].translation)
        along = (head("L Middle01") - head("L Hand")).normalized()
        across = (head("L Index01") - head("L Pinky01")).normalized()
        palm = along.cross(across).normalized()
        # The forearm's frame against the hand's at rest, and the palm normal in each.
        self.offset = rest["L Forearm"].to_3x3().inverted() @ rest["L Hand"].to_3x3()
        self.palm_hand = rest["L Hand"].to_3x3().inverted() @ palm
        palm_forearm = self.offset @ self.palm_hand
        palm_forearm = (palm_forearm - ALONG * palm_forearm.dot(ALONG)).normalized()
        # The wrist's two bends, square to the forearm so the hand takes no roll: extension tips the fingers
        # away from the palm, radial deviation toward the thumb.
        self.extend = ALONG.cross(palm_forearm).normalized()
        if (Matrix.Rotation(0.3, 3, self.extend) @ ALONG).dot(palm_forearm) > 0:
            self.extend.negate()
        self.radial = palm_forearm.copy()
        thumb = self.offset @ (rest["L Hand"].to_3x3().inverted() @ across)
        if (Matrix.Rotation(0.3, 3, self.radial) @ ALONG).dot(thumb) < 0:
            self.radial.negate()
        # Each finger curls toward the palm about the axis square to it and the palm.
        self.curl = {}
        for name in FINGERS:
            bone = stage.arm.data.bones["L " + name]
            direction = (Vector(bone.tail_local) - Vector(bone.head_local)).normalized()
            axis = rest["L " + name].to_3x3().inverted() @ direction.cross(palm)
            tip = rest["L " + name].to_3x3().inverted() @ direction
            local_palm = rest["L " + name].to_3x3().inverted() @ palm
            axis.normalize()
            if (Matrix.Rotation(0.3, 3, axis) @ tip).dot(local_palm) < 0:
                axis.negate()
            self.curl[name] = axis
        # Pronation is the forearm's roll about its own axis; which sign pronates is read off the palm.
        self.pronate = 1.0 if self._turn(0.3) > self._turn(0.0) else -1.0
        self.clavicle_dir = (head("L UpperArm") - head("L Clavicle")).normalized()

    def _turn(self, roll):
        """The palm's turn toward pronation, about the forearm, at an elbow bent 90 degrees from rest."""
        bent = (Matrix.Rotation(math.pi / 2, 3, HINGE) @ Matrix.Rotation(roll, 3, ALONG))
        palm = bent @ self.offset @ self.palm_hand
        hinge = HINGE
        along = bent @ ALONG
        return math.atan2(palm.dot(along.cross(hinge)), palm.dot(hinge))

    def forearm_basis(self, hinge, roll):
        return Matrix.Rotation(hinge, 3, HINGE) @ Matrix.Rotation(self.pronate * roll, 3, ALONG)

    def fk(self, spine, p):
        """The clavicle, upper arm and forearm pose matrices (armature space) for parameters p: the clavicle's
        and upper arm's rotation vectors, the elbow's flexion and the forearm's pronation, in radians."""
        rest = self.rest
        clavicle = spine @ rest["Spine2"].inverted() @ rest["L Clavicle"] @ rotvec_to_matrix(p[:3]).to_4x4()
        upper = clavicle @ rest["L Clavicle"].inverted() @ rest["L UpperArm"] @ rotvec_to_matrix(p[3:6]).to_4x4()
        forearm = upper @ rest["L UpperArm"].inverted() @ rest["L Forearm"] @ self.forearm_basis(p[6], p[7]).to_4x4()
        return clavicle, upper, forearm

    def watch_frame(self, forearm):
        """The worn watch root's world matrix with the forearm posed as given."""
        twist = forearm @ self.rest["L Forearm"].inverted() @ self.rest[TWIST]
        return self.s.arm.matrix_world @ convert.node_frame(twist) @ self.s.mount

    def target(self, stock_watch):
        """Where the worn watch's root goes so its dial is the stock watch's dial."""
        return stock_watch @ Matrix.Translation(STOCK_DIAL - self.s.dial)

    def miss(self, frame, target):
        """How far the worn watch at `frame` is from `target`: the dial centre in metres, the face's tilt and
        its turn about the face in radians, signed."""
        apart = matrix_to_rotvec(target.to_3x3().normalized().transposed() @ frame.to_3x3().normalized())
        return ((frame @ self.s.dial) - (target @ self.s.dial)).length, math.hypot(apart[0], apart[2]), apart[1]

    def joints(self, p):
        """The anatomical angles of a pose in degrees: clavicle elevation, protraction (forward) and roll, the
        upper arm's roll, the elbow's flexion and the forearm's pronation. The clavicle's are taken against
        the body at rest, which no stock bank moves."""
        q = rotvec_to_matrix(p[:3]).to_quaternion()
        clavicle = self.rest["L Clavicle"].to_3x3()
        a = self.clavicle_dir
        b = clavicle @ q.to_matrix() @ clavicle.inverted() @ a
        roll = lambda turn: math.degrees(math.remainder(2.0 * math.atan2(turn.y, turn.w), 2.0 * math.pi))
        return {"clavicle_elevation": math.degrees(math.asin(max(-1, min(1, b.z))) - math.asin(max(-1, min(1, a.z)))),
                "clavicle_protraction": math.degrees(math.atan2(b.y, -b.x) - math.atan2(a.y, -a.x)),
                "clavicle_roll": roll(q), "humeral_roll": roll(rotvec_to_matrix(p[3:6]).to_quaternion()),
                "elbow": math.degrees(p[6]), "pronation": math.degrees(p[7])}

    def solve(self, spine, target, prior, start, previous=None, turn=TURN):
        """Parameters putting the worn watch at `target`, near the `prior` pose and the `previous` frame's
        solution, from `start`, its turn about the face pulled by `turn`; and the miss."""
        steady = (lambda p: STEADY * np.degrees(p - previous)) if previous is not None else (lambda p: [])

        def residual(p):
            _c, _u, forearm = self.fk(spine, p)
            frame = self.watch_frame(forearm)
            pos = (frame @ self.s.dial) - (target @ self.s.dial)
            apart = matrix_to_rotvec(target.to_3x3().normalized().transposed() @ frame.to_3x3().normalized())
            j = self.joints(p)
            limits = [penalty(j["clavicle_elevation"], -CLAVICLE, CLAVICLE),
                      penalty(j["clavicle_protraction"], -CLAVICLE, CLAVICLE),
                      penalty(j["clavicle_roll"], -CLAVICLE_ROLL, CLAVICLE_ROLL),
                      penalty(j["humeral_roll"], -HUMERAL_ROLL, HUMERAL_ROLL)]
            return np.r_[pos * 1000.0 * POSITION, FACE * math.degrees(apart[0]), FACE * math.degrees(apart[2]),
                         turn * math.degrees(apart[1]), PRIOR * np.degrees(p - prior), 20.0 * np.array(limits),
                         steady(p)]

        lo = np.r_[[-0.6] * 3, [-4.0] * 3, math.radians(ELBOW[0]), 0.0]
        hi = np.r_[[0.6] * 3, [4.0] * 3, math.radians(ELBOW[1]), math.radians(PRONATION)]
        x, cost = lm(residual, np.clip(start, lo, hi), lo, hi, iters=150)
        _c, _u, forearm = self.fk(spine, x)
        return x, cost, self.miss(self.watch_frame(forearm), target)

    def solve_anywhere(self, spine, target, prior, tries=40, seed=7):
        """`solve` from the prior and from scattered starts, the best kept."""
        rng = np.random.default_rng(seed)
        best = None
        for i in range(tries):
            start = prior if i == 0 else prior + np.r_[rng.normal(0, 0.15, 3), rng.normal(0, 0.9, 3),
                                                       rng.normal(0, 0.6), rng.uniform(0, 1.5)]
            found = self.solve(spine, target, prior, start)
            if best is None or found[1] < best[1]:
                best = found
        return best

    def prior(self, rec):
        """The stock arm's pose in one frame as parameters: the elbow a pure hinge, the forearm unrolled."""
        q = rec["L Forearm"][1]
        hinge = 2.0 * math.atan2(Vector((q.x, q.y, q.z)).dot(HINGE), q.w)
        return np.r_[matrix_to_rotvec(rec["L Clavicle"][1].to_matrix()), matrix_to_rotvec(rec["L UpperArm"][1].to_matrix()),
                     math.remainder(hinge, 2 * math.pi), 0.0]

    def hand(self, extension, deviation):
        """The hand's basis bent at the wrist by extension and radial deviation (radians), with no roll."""
        swing = self.extend * extension + self.radial * deviation
        angle = swing.length
        turn = Matrix.Rotation(angle, 3, swing.normalized()) if angle > 1e-9 else Matrix.Identity(3)
        return (self.offset.inverted() @ turn @ self.offset).to_quaternion()

    def wrist_of(self, basis):
        """A hand basis's extension and radial deviation in radians, its roll against the forearm dropped."""
        turn = (self.offset @ basis.to_matrix() @ self.offset.inverted()).to_quaternion()
        twist = Quaternion(ALONG, 2.0 * math.atan2(Vector((turn.x, turn.y, turn.z)).dot(ALONG), turn.w))
        swing = turn @ twist.inverted()
        vector = Vector((swing.x, swing.y, swing.z))
        if vector.length < 1e-12:
            return 0.0, 0.0
        rotvec = vector.normalized() * swing.angle
        return rotvec.dot(self.extend), rotvec.dot(self.radial)

    def open_fingers(self, curled=1.0):
        """The open hand, or its curl scaled toward a loose fist: each left finger bone's basis."""
        out = {}
        for finger, curls in FINGER_CURL.items():
            for joint, curl in enumerate(curls, start=1):
                name = "%s0%d" % (finger, joint)
                out["L " + name] = Matrix.Rotation(math.radians(curl * curled), 3, self.curl[name]).to_quaternion()
        return out

    def basis(self, p, extension, deviation, fingers):
        """Every left bone's basis for arm parameters p, the wrist's bend and the fingers' bases."""
        out = {"L Clavicle": rotvec_to_matrix(p[:3]).to_quaternion(),
               "L UpperArm": rotvec_to_matrix(p[3:6]).to_quaternion(),
               "L Forearm": self.forearm_basis(p[6], p[7]).to_quaternion(),
               "L Hand": self.hand(extension, deviation)}
        out.update(fingers)
        return out

    def hand_vs_forearm(self, forearm, hand):
        """The hand's turn from its rest against the forearm's, from their posed bone matrices: the roll about
        the forearm's own axis and the bend away from it, in degrees."""
        turn = (forearm.to_3x3().inverted() @ hand.to_3x3() @ self.offset.inverted()).to_quaternion()
        twist = 2.0 * math.atan2(turn.y, turn.w)
        swing = turn @ Quaternion((0, 1, 0), twist).inverted()
        return math.degrees(twist), math.degrees(swing.angle)
