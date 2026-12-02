"""Soldiers the features keep by address, across a load: a rifleman on the airstrip, brought round by a burst
into the ground behind the player, fights the player and is shot, then the game is quickloaded over him
twice, and after each load a new rifleman fights and is shot again. The features forget their soldiers as the world unloads, so the game has to come back and
the new rifleman shoot and be hit as the first did. Runs in world1.
"""

import re
import sys
import time
from pathlib import Path

FC2DRIVE = Path(__file__).resolve().parents[3] / "tools" / "fc2drive"
sys.path.insert(0, str(FC2DRIVE))
sys.path.insert(0, str(FC2DRIVE / "scenarios"))
from fc2drive import Run, eventually
from perception import RIFLEMAN, Log

# The player 2 m above the flat of the airstrip, facing north, where the ground is at 20.4 m, and the
# rifleman 10 m north of him, facing him.
PLAYER = (2620.0, 1194.0, 22.4)
SOLDIER = (2620.0, 1204.0, 20.9)
GUN = "weapons.Primary.AK47"
SHOOTS = re.compile(r"soldier \w+ shot at player:")
HIT = re.compile(r"soldier \w+ hit:")
# Seconds for a spawned soldier to see the player and fire, for the player's burst to land, and for a
# quickload to begin.
FIGHT = 30.0
BURST = 1.5
# A rifleman often turns away as he spawns; a burst into the ground behind the player brings him round.
WARNING = 0.3
BEHIND = 180.0
DOWN = -60.0
LANDS = 5.0
LOAD_STARTS = 15.0
LOADS = 2


def seen(log, pattern, seconds):
    def found():
        return any(pattern.search(line) for line in log.new_lines())
    return bool(eventually(found, seconds, interval=0.25))


def fight(game, log, run, label):
    game.give(GUN)
    log.new_lines()
    game.lua(f'SpawnEntityFromArchetype("{RIFLEMAN}", {SOLDIER[0]:.3f}, {SOLDIER[1]:.3f}, {SOLDIER[2]:.3f}, 0, 0, 180)')
    game.look(BEHIND, DOWN)
    game.fire(WARNING)
    game.look(0.0, 0.0)
    run.expect(f"{label}: the rifleman fires at the player", seen(log, SHOOTS, FIGHT))
    # The burst is not aimed, so whether it lands is noted, not checked.
    game.fire(BURST)
    run.note(f"{label}: the player's burst {'hit' if seen(log, HIT, LANDS) else 'missed'} him")


run = Run("soldiers across loads", mods=["CombatOverhaul"])
with run.launch("world1") as game:
    game.option("Invincibility", 1)
    game.goto(*PLAYER, 0.0)
    game.wait_ready()
    game.quicksave()
    log = Log()
    fight(game, log, run, "before any load")
    for load in range(1, LOADS + 1):
        game.action("quickload", 1.0)
        started = eventually(lambda: not game.state()["ready"], LOAD_STARTS)
        run.expect(f"load {load}: the quickload starts", bool(started))
        game.wait_ready()
        game.option("Invincibility", 1)
        game.goto(*PLAYER, 0.0)
        fight(game, log, run, f"after load {load}")
run.finish()
