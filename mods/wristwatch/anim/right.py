"""The right thumb and index, whose tips touch the stock watch's 78 mm bezel, brought onto the worn watch's
39 mm rim: only their bones turn, on top of their stock tracks; the arm, the hand and the other fingers keep
theirs.
"""
import math

import numpy as np
from mathutils import Matrix, Vector

from stage import *  # noqa: F401,F403

DIGITS = ("Thumb", "Index")
# A digit follows the worn rim fully within NEAR of the stock case and not at all from FAR on, and its tip
# is brought to TOUCH from the rim, in metres.
NEAR, FAR = 0.006, 0.02
TOUCH = 0.001
# How many tries a tip gets to touch the rim, and how far one cutting into the watch is moved out per try,
# in metres.
TRIES, STEP = 16, 0.002
# How many halvings close in on the nearest place a digit cuts nothing.
BISECT = 6
# The most a digit's joints curl further or open, and spread, on top of the stock pose, in degrees; and how
# hard a frame's turns are held to its neighbour's, per degree.
CURL, OPEN, SPREAD = 55.0, 25.0, 15.0
STEADY = 0.1
# The tips' goals are smoothed over time with a Gaussian of this many frames.
SMOOTH = 1.5
# A digit that would still cut the left forearm or the watch is held back toward its stock pose in steps of
# HOLD_BACK of the way, the hold-back eased out over EASE frames either side.
HOLD_BACK, EASE = 0.05, 3
RIGHT_ARM = ["R " + name for name in ARM]
RIGHT_BONES = RIGHT_ARM + ["R " + name for name in FINGERS]
RIGHT_FINGER_BONES = ["R %s0%d" % (digit, joint) for digit in DIGITS for joint in (1, 2, 3)]


class Right:
    def __init__(self, stage):
        self.s = stage
        arm = stage.arm
        rest = self.rest = stage.rest
        along = (Vector(rest["R Hand"].translation) - Vector(rest["R Forearm"].translation)).normalized()
        back = Vector((0, -1, 0))
        palm = -(back - along * back.dot(along)).normalized()
        self.curl, self.spread = {}, {}
        for name in FINGERS:
            bone = arm.data.bones["R " + name]
            bone_along = (Vector(bone.tail_local) - Vector(bone.head_local)).normalized()
            parent = bone.parent.name
            if parent != "R Hand" and parent[2:] not in FINGERS:
                raise ValueError("%s hangs off %s" % (name, parent))
            self.curl[name] = (rest["R " + name].to_3x3().inverted() @ bone_along.cross(palm)).normalized()
            self.spread[name] = (rest["R " + name].to_3x3().inverted() @ palm).normalized()
        self.length = {n: arm.data.bones["R " + n].length for n in FINGERS}

    def digit_tail(self, finger, hand, bases, delta):
        """The finger's tail in armature space with `delta` = (curl 1, curl 2, curl 3, spread 1) added."""
        r = self.rest
        names = ["%s0%d" % (finger, j) for j in (1, 2, 3)]
        matrix, parent = hand, "Hand"
        for j, name in enumerate(names):
            basis = bases["R " + name].to_matrix() @ self.turn(name, delta, j)
            matrix = matrix @ r["R " + parent].inverted() @ r["R " + name] @ basis.to_4x4()
            parent = name
        return matrix @ Vector((0, self.length[names[2]], 0))

    def turn(self, name, delta, joint):
        turn = Matrix.Rotation(delta[joint], 3, self.curl[name])
        if joint == 0:
            turn = Matrix.Rotation(delta[3], 3, self.spread[name]) @ turn
        return turn

    def solve_digit(self, finger, hand, bases, goal, near=None, start=None):
        """The delta putting the finger's tail at `goal` (armature space) within the joints' reach, kept near
        the delta `near` if given; solved from `start`, else from `near`, else from the stock pose."""
        steady = STEADY if near is not None else 0.0
        near = np.zeros(4) if near is None else near
        start = near if start is None else start

        def residual(d):
            tail = self.digit_tail(finger, hand, bases, d)
            deg = np.degrees(d)
            return np.r_[(tail - goal) * 1000.0, 0.05 * deg, steady * (deg - np.degrees(near))]

        lo = np.radians([-OPEN] * 3 + [-SPREAD])
        hi = np.radians([CURL] * 3 + [SPREAD])
        d, _cost = lm(residual, start, lo, hi, iters=80)
        return d

    def with_delta(self, finger, bases, d):
        """The finger's bases with a delta added to each joint."""
        return {"R %s0%d" % (finger, j): (bases["R %s0%d" % (finger, j)].to_matrix() @ self.turn(
            "%s0%d" % (finger, j), d, j - 1)).to_quaternion() for j in (1, 2, 3)}

    @staticmethod
    def pieces(digit):
        """A digit's three bones and the left forearm as arm_points pieces; arm_points gives every group's
        vertices besides. The left hand is not one: it makes way for the right hand itself."""
        return {"digit": lambda g: g in ("R %s01" % digit, "R %s02" % digit, "R %s03" % digit),
                "left": lambda g: g.startswith("L ") and "Forearm" in g}

    def cut(self, digit, watch):
        """How the digit as posed now cuts the left forearm and the worn watch (`watch`, its world BVH), and
        its tip's gap to the worn case with the point pair."""
        groups, trees, _v = self.s.arm_points(self.pieces(digit))
        frame = self.s.case_frame(self.s.case_worn)
        return (cuts(trees["digit"], trees["left"]) + cuts(trees["digit"], watch),
                gap(frame, self.s.case_worn, groups["R %s03" % digit]))

    def scene(self, d, left_bases, apply):
        """Pose a frame with its left arm and stock right hand: the hand, the stock digit bases, the worn
        case's frame, the watch as a world BVH, the dial's centre and its outward normal."""
        apply(d["rec"], left_bases)
        self.s.place_worn()
        worn = self.s.case_frame(self.s.case_worn)
        return (self.s.arm.pose.bones["R Hand"].matrix.copy(), {n: d["rec"][n][1] for n in RIGHT_FINGER_BONES},
                worn, placed(worn, self.s.whole_worn), worn @ self.s.dial,
                (worn.to_3x3() @ Vector((0, -1, 0))).normalized())

    def touch(self, digit, d, left_bases, apply):
        """Where the digit's tail goes in one frame (armature space): its touch on the stock bezel carried to
        the worn rim and brought to TOUCH from it, the nearest try that cuts nothing; its weight; and the
        turns that put it there."""
        stage = self.s
        hand, stock, worn, watch, centre, outward = self.scene(d, left_bases, apply)
        groups, _t, _v = stage.arm_points()
        found, _p, q = gap(d["case"], stage.case_stock, groups["R %s03" % digit])
        tail = self.digit_tail(digit, hand, stock, np.zeros(4))
        weight = 1.0 - smooth((found - NEAR) / (FAR - NEAR))
        if weight <= 0.0:
            return tail, 0.0, np.zeros(4)
        # The touched point on the stock bezel, at half size about the root on the worn one; the tail moved by
        # what moves the touched point.
        mw_inv = stage.arm.matrix_world.inverted()
        goal = tail + mw_inv.to_3x3() @ (worn @ (0.5 * (d["case"].inverted() @ q)) - q)
        best, delta, cutting = None, None, None

        def place(goal, delta):
            delta = self.solve_digit(digit, hand, stock, goal, start=delta)
            apply(d["rec"], left_bases | stock | self.with_delta(digit, stock, delta))
            return (delta,) + self.cut(digit, watch)

        for _ in range(TRIES):
            delta, hits, (now, a, b) = place(goal, delta)
            if not hits and (best is None or abs(now - TOUCH) < best[0]):
                best = (abs(now - TOUCH), goal.copy(), delta)
            if hits:
                cutting = goal.copy()
                # Cutting in, the nearest surface says nothing of the way out: out from the dial's axis and up
                # off its face.
                away = a - centre
                away = away - outward * away.dot(outward)
                goal = goal + mw_inv.to_3x3() @ (away.normalized() + 0.5 * outward).normalized() * STEP
            elif abs(now - TOUCH) < 0.0003:
                break
            else:
                goal = goal + mw_inv.to_3x3() @ (b - a).normalized() * (now - TOUCH)
        # Where the digit's pad meets the rim before its tip comes near, the nearest place between the last
        # goal that cut and the best that did not.
        if best is not None and cutting is not None and best[0] > 0.0005:
            clear = best[1]
            for _ in range(BISECT):
                middle = clear.lerp(cutting, 0.5)
                delta, hits, (now, _a, _b) = place(middle, delta)
                if hits:
                    cutting = middle
                else:
                    clear = middle
                    if abs(now - TOUCH) < best[0]:
                        best = (abs(now - TOUCH), middle.copy(), delta)
        return (best[1], weight, best[2]) if best else (tail, weight, np.zeros(4))

    def bake(self, frames, left_bases, apply, loop=False):
        """The thumb's and index's bases per frame: each tail's goal from `touch`, smoothed over time in the
        hand's frame among the frames it touches in (round the wrap for a loop), then weighted by how near the
        stock tip is to the stock case; wherever the digit still cuts the watch or the left forearm, held back
        toward its stock pose, which cuts neither, by the least that clears, eased over the frames around."""
        goals, tails, weights, found = [], [], [], []
        for f, d in enumerate(frames):
            hand, stock, *_rest = self.scene(d, left_bases[f], apply)
            row, still, weight_row, turns = [], [], [], []
            for digit in DIGITS:
                goal, weight, delta = self.touch(digit, d, left_bases[f], apply)
                row += list(hand.inverted() @ goal)
                still += list(hand.inverted() @ self.digit_tail(digit, hand, stock, np.zeros(4)))
                weight_row += [weight] * 3
                turns.append(delta)
            goals.append(row)
            tails.append(still)
            weights.append(weight_row)
            found.append(turns)
        goals, tails, weights = np.array(goals), np.array(tails), np.array(weights)
        touching = (weights > 0.0).astype(float)
        if loop:
            goals = close_loop(goals)
        spread = gaussian(goals * touching, SMOOTH, loop) / np.maximum(gaussian(touching, SMOOTH, loop), 1e-9)
        goals = tails + weights * (np.where(touching > 0, spread, tails) - tails)
        held = np.zeros((len(frames), len(DIGITS)))
        for _ in range(3):
            eased, deltas = self.eased(held, loop), np.zeros((len(frames), 4 * len(DIGITS)))
            near = [None] * len(DIGITS)
            # Each frame is solved from the one before, so a digit keeps one way of reaching.
            for f, d in enumerate(frames):
                hand, stock, _w, watch, _c, _o = self.scene(d, left_bases[f], apply)
                for i, digit in enumerate(DIGITS):
                    goal, tail = (hand @ Vector(row[3 * i:3 * i + 3]) for row in (goals[f], tails[f]))
                    back = eased[f][i]
                    while True:
                        # From the previous frame's turns, else from those the touch was found with, else from
                        # the stock pose, whichever first cuts nothing.
                        starts = ([(near[i], None)] if near[i] is not None else []) + [(None, found[f][i]), (None, None)]
                        for steady, start in starts:
                            delta = self.solve_digit(digit, hand, stock, goal.lerp(tail, back), steady, start)
                            apply(d["rec"], left_bases[f] | stock | self.with_delta(digit, stock, delta))
                            clear = not self.cut(digit, watch)[0]
                            if clear:
                                break
                        if back >= 1.0 or clear:
                            break
                        back = min(1.0, back + HOLD_BACK)
                    held[f][i] = max(held[f][i], back)
                    near[i] = deltas[f][4 * i:4 * i + 4] = delta
            if np.allclose(self.eased(held, loop), eased):
                break
        if loop:
            # The loop closed: its last frame made its first, the drift spread over the rest, and any frame
            # that then cuts kept as solved.
            closed = close_loop(deltas)
            for f, d in enumerate(frames):
                hand, stock, _w, watch, _c, _o = self.scene(d, left_bases[f], apply)
                apply(d["rec"], left_bases[f] | {k: v for i, digit in enumerate(DIGITS)
                                                 for k, v in self.with_delta(digit, stock, closed[f][4 * i:4 * i + 4]).items()})
                if not any(self.cut(digit, watch)[0] for digit in DIGITS):
                    deltas[f] = closed[f]
        out = []
        for f, d in enumerate(frames):
            stock = {n: d["rec"][n][1] for n in RIGHT_FINGER_BONES}
            bases = {}
            for i, digit in enumerate(DIGITS):
                bases.update(self.with_delta(digit, stock, deltas[f][4 * i:4 * i + 4]))
            out.append(bases)
        return out

    @staticmethod
    def eased(held, loop):
        """Each frame's hold-back eased out over EASE frames either side (round the wrap for a loop)."""
        count = len(held)
        out = np.zeros_like(held)
        for g in range(count):
            for f in range(count):
                apart = abs(g - f)
                if loop:
                    apart = min(apart, count - 1 - apart)
                out[g] = np.maximum(out[g], held[f] * smooth(1.0 - apart / (EASE + 1.0)))
        return out
