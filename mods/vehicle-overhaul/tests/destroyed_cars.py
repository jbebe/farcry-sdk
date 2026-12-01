"""Cars destroyed while the overhaul tunes them, and new ones in their place: Datsuns spawned on the
airstrip, one of them driven, cleared and spawned again, then quickloaded away twice. Each car's end
runs the plugin's hook on the car's destructor, so the game has to come back each time.
Runs in world1.
"""

import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "tools" / "fc2drive"))
from fc2drive import Run, eventually

ARCHETYPE = "vehicle.Land.Datsun"
# Side by side on the flat of the airstrip, facing west, the ground at 20.4 m; the first one's driver's door
# 1.8 m south of it.
CARS = [(2620.0 + 6.0 * i, 1200.0, 20.4) for i in range(4)]
DOOR = 1.8
# Seconds for a car's sound and parts updates to pair it and the physics to tune it, for getting in or
# out, for the car to roll to a stop, for a quickload to begin, and for the renderer warm-up after the
# last load to end.
TUNED = 3.0
SEAT = 8.0
STOP = 3.0
LOAD_STARTS = 15.0
WARM_UP = 2.0
ROUNDS = 2
LOADS = 2


def spawn_cars(game):
    for x, y, z in CARS:
        game.spawn(ARCHETYPE, x, y, z + 0.5, 90.0)
    time.sleep(TUNED)


run = Run("cars destroyed while tuned", mods=["VehicleOverhaul"])
with run.launch("world1") as game:
    game.option("Invincibility", 1)
    game.goto(CARS[0][0], CARS[0][1] - DOOR - 4.0, CARS[0][2] + 2.0, 0.0)
    game.wait_ready()
    game.quicksave()
    for round in range(1, ROUNDS + 1):
        spawn_cars(game)
        game.goto(CARS[0][0], CARS[0][1] - DOOR, CARS[0][2] + 2.0, 0.0)
        time.sleep(1.0)
        game.action("use", 1.0)
        run.expect(f"round {round}: in the first car", bool(eventually(lambda: game.state()["in_vehicle"], SEAT)))
        game.action("move", 1.0, 0.0)
        time.sleep(2.0)
        game.action("move", 0.0, 0.0)
        time.sleep(STOP)
        game.action("exitvehicle", 1.0)
        run.expect(f"round {round}: out of it", bool(eventually(lambda: not game.state()["in_vehicle"], SEAT)))
        game.clear()
        time.sleep(1.0)
        run.expect(f"round {round}: the cars cleared, the game runs", game.state()["ok"])
    spawn_cars(game)
    for load in range(1, LOADS + 1):
        game.action("quickload", 1.0)
        started = eventually(lambda: not game.state()["ready"], LOAD_STARTS)
        run.expect(f"load {load}: the quickload starts", bool(started))
        game.wait_ready()
        run.expect(f"load {load}: the game is back", True)
        spawn_cars(game)
    time.sleep(WARM_UP)
run.finish()
