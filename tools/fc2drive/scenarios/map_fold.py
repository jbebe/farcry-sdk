"""Map Overhaul's two formats on the hill south-east of Pala: the map out folded to the panel the player is
in, looked at and read close, R putting it away and taking it out full, and again folded, the monocular over
it and down again, and put away and out again, folded.

    python map_fold.py

Needs Map Overhaul's layer in the install.
"""

import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
from fc2drive import Run, launch

HILL = (2678.0, 2365.0, 53.2, 37.0)
# Seconds for the gun to go and the map to come up, and for a format or the monocular to change.
GADGET_SECONDS = 4.0
CHANGE_SECONDS = 2.0
# R's way through: the map going away, then out in the other format.
GOING_SECONDS = 0.5
# The look down at the sheet, which is held below the level view: about 40 degrees.
LOOK_DOWN = -0.55


def look(game, yaw, pitch):
    game.action("look", yaw, pitch)
    time.sleep(0.6)
    game.action("look", 0.0, 0.0)
    time.sleep(1.0)


def press(game, signal, seconds=CHANGE_SECONDS):
    game.action(signal, 1.0)
    time.sleep(seconds)


def main():
    run = Run("map fold")
    with launch("world1") as game:
        game.option("Invincibility", 1)
        game.fix_light(hour=12)
        game.goto(*HILL)
        time.sleep(3.0)
        press(game, "toggle_gadget", GADGET_SECONDS)
        run.shot(game, "out, folded")
        look(game, 0.0, LOOK_DOWN)
        run.shot(game, "folded, looked down")
        press(game, "startshooting", 1.0)
        run.shot(game, "folded, read close")
        # As the map's own input set answers left mouse let go.
        press(game, "toggleicons", 1.0)
        press(game, "flipside", GOING_SECONDS)
        run.shot(game, "R: going away")
        time.sleep(GADGET_SECONDS)
        run.shot(game, "R: out open")
        press(game, "flipside", GOING_SECONDS)
        run.shot(game, "R again: going away")
        time.sleep(GADGET_SECONDS)
        run.shot(game, "R again: out folded")
        press(game, "draw_monocular", GADGET_SECONDS)
        run.shot(game, "monocular")
        press(game, "holster_monocular")
        run.shot(game, "monocular down: folded")
        press(game, "toggle_gadget", GADGET_SECONDS)
        press(game, "toggle_gadget", GADGET_SECONDS)
        run.shot(game, "out again, folded")


if __name__ == "__main__":
    main()
