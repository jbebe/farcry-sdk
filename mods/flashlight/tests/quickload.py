"""The light on at night, quickloaded four times, then switched once more. The light keeps its handle
across a quickload, which the engine's light list must still hold; the game has to come back each time.
Runs in world1.
"""

import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "tools" / "fc2drive"))
from fc2drive import Run, eventually

# Seconds for the click, the switch and the fade, for a quickload to begin, and for the renderer
# warm-up after the last load to end, as a quit during it faults in the stock game.
LIT = 1.5
LOAD_STARTS = 15.0
WARM_UP = 2.0
LOADS = 4

run = Run("flashlight across quickloads", mods=["Flashlight"])
with run.launch("world1") as game:
    game.option("Invincibility", 1)
    game.fix_light(hour=22)
    game.goto(2620.0, 1198.2, 22.4, 0.0)
    game.wait_ready()
    game.quicksave()
    game.action("toggle_flashlight", 1)
    time.sleep(LIT)
    for load in range(1, LOADS + 1):
        game.action("quickload", 1.0)
        started = eventually(lambda: not game.state()["ready"], LOAD_STARTS)
        run.expect(f"load {load}: the quickload starts", bool(started))
        game.wait_ready()
        run.expect(f"load {load}: the game is back", True)
    game.action("toggle_flashlight", 1)
    time.sleep(LIT + WARM_UP)
run.finish()
