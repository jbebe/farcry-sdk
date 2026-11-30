"""The map's icons across loads: the map out in the hand and quickloaded four times, then a Datsun's
dashboard map showing from its seat and quickloaded twice. Each load frees a map the fix was placing,
and the game has to come back each time. Runs in world1.
"""

import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "tools" / "fc2drive"))
from fc2drive import Run, eventually

# Seconds for the gun to go and the map to come up and have its markers placed, for a quicksave to be
# written, for a quickload to begin, and for the renderer warm-up after the last load to end, as a quit
# during it faults in the stock game.
MAP_UP = 4.0
SAVED = 5.0
LOAD_STARTS = 15.0
WARM_UP = 2.0
# Seconds for a spawned car to settle on its wheels, and for the player to be in its seat.
CAR_SETTLES = 2.0
SEATED = 6.0
LOADS_ON_FOOT = 4
LOADS_IN_CAR = 2
# The Datsun on the airstrip's flat, facing west, and the player at its driver's door, as in fc2drive's
# map scenario.
CAR = (2620.0, 1200.0, 20.4)
CAR_DOOR = 1.8
CAR_ARCHETYPE = "vehicle.Land.Datsun"


def map_out_then_load(game, label):
    game.action("toggle_gadget", 1.0)
    time.sleep(MAP_UP)
    run.shot(game, f"{label}: before the load")
    game.action("quickload", 1.0)
    started = eventually(lambda: not game.state()["ready"], LOAD_STARTS)
    run.expect(f"{label}: the quickload starts", bool(started))
    game.wait_ready()
    run.expect(f"{label}: the game is back", True)


run = Run("map icons across loads", mods=["UFCP"])
with run.launch("world1") as game:
    game.option("Invincibility", 1)
    game.fix_light(hour=12)
    game.goto(CAR[0], CAR[1] - CAR_DOOR, CAR[2] + 2.0, 0.0)
    game.wait_ready()
    game.action("quicksave", 1.0)
    time.sleep(SAVED)

    for load in range(1, LOADS_ON_FOOT + 1):
        map_out_then_load(game, f"on foot, load {load}")

    for load in range(1, LOADS_IN_CAR + 1):
        game.spawn(CAR_ARCHETYPE, CAR[0], CAR[1], CAR[2] + 0.5, 90.0)
        time.sleep(CAR_SETTLES)
        game.action("use", 1.0)
        seated = eventually(lambda: game.state()["in_vehicle"], SEATED)
        run.expect(f"in the car, load {load}: seated", bool(seated))
        map_out_then_load(game, f"in the car, load {load}")
    time.sleep(WARM_UP)
run.finish()
