"""Combat Overhaul's weapon damage on the test range. The player, crouched so the round lands on the
body, shoots a rifleman who stands 10 m off with his back turned, a single shot at a time with each gun,
until he drops; a shotgun from 2 m and 5 m as well. Each hit is read from the combat log and held against
what mods\\combat-overhaul\\data\\weapons.py gives the gun: the health it takes where it landed, and how
many body hits drop him. Then a rifleman shoots the player, invincibility off, until two hits have landed,
which take his round's own damage by the difficulty.

    python damage.py
    python damage.py --only Primary.AK47,Primary.SPAS12
"""

import argparse
import math
import re
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from perception import (CLEAR, GROUND, LANE_MIDDLE, PLAYER_ABOVE, RIFLEMAN, SAVE, SOLDIER_DROP, Log, put, spawn,
                        spawn_yaw)

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
from fc2drive import Run

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "mods" / "combat-overhaul" / "data"))
from weapons import (BODY_KILLS, BUCKSHOT, GUNS as GUN_ROUNDS, HIT_LOCATIONS, body_hits, curve_damage,
                     impact_level, player_factor)

TARGET = 10.0
CLOSE = (2.0, 5.0)
SHOOTER = 20.0
# Presses of the trigger at one soldier before he is given up, the seconds a press's first hit is waited
# for, and the seconds its other hits are read for after it.
PRESSES = 20
PRESS_SECONDS = 1.2
PELLET_SECONDS = 0.3
SETTLE = 2.0
# The height above a soldier's feet the view is pointed at: on the body whether he stands or kneels.
CHEST = 1.0
PLAYER_HITS = 2
SHOOTER_LIMIT = 30.0
# The guns the range's library holds and a hand takes: not the mounts, the M2 or the DLC's.
SKIPPED = ("MountedWeapons.", "Special.M2", "DLC1.")
SOLDIERS_GUN = "weapons.Primary.AK47"
# How far a hit's health may be off the expected.
TOLERANCE = 1.5
SOLDIER_HIT = re.compile(r"soldier \w+ hit: \w+ level (\d+), ([\w ]+), at (\S+) m, (.*?) \(")
HEALTH = re.compile(r"health (\S+) -> (\S+?)(?:, (killed|wounded))?$")
# The player's health bars, each a fifth of his maximum.
BARS = 5
PLAYER_HIT = re.compile(r"player hit: \w+ level (\d+), ([\w ]+), at (\S+) m, health (\S+) -> (\S+) of ([\d.]+)")


def first_match(log, pattern, seconds, kept=None):
    """The first line `pattern` finds in the log within `seconds`, or None; every line read goes on `kept`."""
    end = time.monotonic() + seconds
    while time.monotonic() < end:
        lines = log.new_lines()
        if kept is not None:
            kept.extend(lines)
        if hit := next((m for m in map(pattern.search, lines) if m), None):
            return hit
        time.sleep(0.05)
    return None


def face_shooter(game, log, archetype=RIFLEMAN):
    """A soldier SHOOTER m east of the player, who faces away from him, with the log read up to now."""
    west = spawn_yaw(-1.0, 0.0)
    put(game, *LANE_MIDDLE, west)
    log.new_lines()
    spawn(game, (LANE_MIDDLE[0] + SHOOTER, LANE_MIDDLE[1]), west, archetype)
    # A shot away from him alerts him: an idle soldier does not open fire.
    game.fire(0.05)


def press_hits(log):
    """The soldier hits one press of the trigger makes: each one's level, body part, and the health before
    and after with how it ended, or None for a hit on a soldier already down."""
    found = []
    end = time.monotonic() + PRESS_SECONDS
    while time.monotonic() < end:
        for match in filter(None, map(SOLDIER_HIT.search, log.new_lines())):
            if not found:
                end = time.monotonic() + PELLET_SECONDS
            health = HEALTH.match(match.group(4))
            found.append((int(match.group(1)), match.group(2),
                          health and (float(health.group(1)), float(health.group(2)), health.group(3))))
        time.sleep(0.05)
    return found


def dropped(hits):
    return any(health is None or health[2] for _, _, health in hits)


def aim(game, soldier):
    """Points the view at the soldier's chest where he stands now."""
    eye = game.state()["camera"]["pos"]
    feet = game.entity(soldier)["pos"]
    dx, dy = feet[0] - eye[0], feet[1] - eye[1]
    game.look(spawn_yaw(dx, dy), math.degrees(math.atan2(feet[2] + CHEST - eye[2], math.hypot(dx, dy))))


def shoot_down(game, log, distance):
    """Single shots at a rifleman `distance` m off, his back turned, until he drops: the hits of each
    press that hit him."""
    game.clear()
    game.goto(*LANE_MIDDLE, GROUND + PLAYER_ABOVE, spawn_yaw(1.0, 0.0))
    game.action("crouch", 1.0)
    soldier = game.spawn(RIFLEMAN, LANE_MIDDLE[0] + distance, LANE_MIDDLE[1], GROUND + SOLDIER_DROP,
                         spawn_yaw(1.0, 0.0))
    time.sleep(SETTLE)
    log.new_lines()
    shots = []
    for _ in range(PRESSES):
        aim(game, soldier)
        game.fire(0.05)
        if hits := press_hits(log):
            shots.append(hits)
            if dropped(hits):
                break
    game.action("crouch", 1.0)
    return shots


def check(run, gun, distance, shots):
    """Holds one soldier's hits against the gun's data, and notes them."""
    scale = player_factor(gun)
    count = 1 if gun in BODY_KILLS else body_hits(gun, scale)
    hits = [hit for shot in shots for hit in shot]
    told = []
    for level, part, health in hits:
        if health is None:
            told.append(f"{part} on the downed")
            continue
        before, after, ended = health
        told.append(f"{part} {before:.0f}->{after:.0f}{' ' + ended if ended else ''}")
        share = HIT_LOCATIONS.get(part.capitalize())
        if ended or share is None:
            continue
        expected = curve_damage(level) * float(share) * scale
        run.expect(f"{gun} at {distance:.0f} m: a {part} hit at level {level} takes {expected:.1f}",
                   abs(before - after - expected) <= TOLERANCE, f"took {before - after:.1f}")
    if dropped(hits) and all(part == "torso" for _, part, _ in hits):
        run.expect(f"{gun} at {distance:.0f} m: {count} body hits drop him", len(hits) == count,
                   f"{len(hits)} did")
    if GUN_ROUNDS[gun][0] == BUCKSHOT and shots:
        first = shots[0]
        run.expect(f"{gun} at {distance:.0f} m: the first shell leaves him standing",
                   not dropped(hit for hit in first if hit[1] != "head"),
                   f"{len(first)} pellets hit, {sum(part == 'torso' for _, part, _ in first)} on the body")
    run.note(f"{gun:<30} {distance:>4.0f} m | x{scale:.4f}, {count} body hits | "
             f"{'dropped' if dropped(hits) else 'still up'} by {len(shots)} shots: {'; '.join(told) or 'no hit'}")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--only", help="guns as weapons.py names them, comma-separated")
    only = parser.parse_args().only
    guns = only.split(",") if only else [gun for gun in GUN_ROUNDS if not gun.startswith(SKIPPED)]
    run = Run("damage", mods=["combat-overhaul"])
    log = Log()
    with run.launch(SAVE) as game:
        game.option("Invincibility", 1)
        for gun in guns:
            game.give("weapons." + gun)
            for distance in (TARGET, *(CLOSE if GUN_ROUNDS[gun][0] == BUCKSHOT else ())):
                check(run, gun, distance, shoot_down(game, log, distance))
                run.shot(game, f"{gun} at {distance:.0f} m")
        game.clear()
        game.lua(CLEAR)
        game.option("Invincibility", 0)
        face_shooter(game, log)
        hits = []
        end = time.monotonic() + SHOOTER_LIMIT
        while len(hits) < PLAYER_HITS and time.monotonic() < end:
            hits += [m for m in map(PLAYER_HIT.search, log.new_lines()) if m]
            time.sleep(0.05)
        game.lua(CLEAR)
        game.option("Invincibility", 1)
        level = impact_level(*GUN_ROUNDS[SOLDIERS_GUN.partition(".")[2]])
        for hit in hits[:PLAYER_HITS]:
            taken = float(hit.group(4)) - float(hit.group(5))
            run.expect(f"a rifleman's hit on the player is his round's level {level}", int(hit.group(1)) == level,
                       f"level {hit.group(1)}, {hit.group(2)} at {hit.group(3)} m, took {taken:.0f} of "
                       f"{curve_damage(level):.0f} by the difficulty")
        if not hits:
            run.note("rifleman on the player | never hit him")
    run.finish()


if __name__ == "__main__":
    main()
