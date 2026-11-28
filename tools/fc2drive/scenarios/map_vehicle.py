"""Map Overhaul's folded map in a Datsun's driver seat on the airstrip: taken out, looked at ahead and down
over the right knee, the view turned left and right, which should leave it there, R putting it away and taking
it out folded again, and put away, the right hand back on the wheel.

    python map_vehicle.py

Needs Map Overhaul's layer in the install.
"""

import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
from fc2drive import Run, launch

# The Datsun on the flat of the airstrip, facing west, its driver's door on the south side, where the player
# stands facing it; the ground there is at 20.4 m.
CAR = (2620.0, 1200.0, 20.4)
CAR_DOOR = 1.8
CAR_ARCHETYPE = "vehicle.Land.Datsun"
GADGET_SECONDS = 4.0
# The look down at the thigh, as far as a vehicle's view goes.
LOOK_DOWN = -1.6


def look(game, yaw, pitch):
    game.action("look", yaw, pitch)
    time.sleep(0.6)
    game.action("look", 0.0, 0.0)
    time.sleep(1.0)


def main():
    run = Run("map vehicle")
    with launch("world1") as game:
        game.option("Invincibility", 1)
        game.fix_light(hour=12)
        game.lua(f'SpawnEntityFromArchetype("{CAR_ARCHETYPE}", {CAR[0]:.3f}, {CAR[1]:.3f}, {CAR[2] + 0.5:.3f}, 0, 0, 90)')
        game.goto(CAR[0], CAR[1] - CAR_DOOR, CAR[2] + 2.0, 0.0)
        time.sleep(3.0)
        game.action("use", 1.0)
        time.sleep(3.0)
        run.note(f"in the car: {game.state()['in_vehicle']}")
        game.action("toggle_gadget", 1.0)
        time.sleep(GADGET_SECONDS)
        run.shot(game, "out, ahead")
        look(game, 0.0, LOOK_DOWN)
        run.shot(game, "looked down at the thigh")
        look(game, -0.5, 0.0)
        run.shot(game, "looked left")
        look(game, 1.0, 0.0)
        run.shot(game, "looked right")
        look(game, -0.5, 0.0)
        game.action("flipside", 1.0)
        time.sleep(0.2)
        run.shot(game, "R: going away")
        time.sleep(GADGET_SECONDS)
        run.shot(game, "R: out folded again")
        game.action("toggle_gadget", 1.0)
        time.sleep(GADGET_SECONDS)
        run.shot(game, "put away")


if __name__ == "__main__":
    main()
