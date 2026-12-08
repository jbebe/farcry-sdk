"""A taken post stays taken across a quickload: the post is taken, the game quicksaved and quickloaded, and the
guards come back reported spawned friendly, with no hostile spawn and no hit on the player, who stands 20 m
from them with god mode off, so that a hit would show. The save is deleted when the game closes.
"""

import time

from outpost import PLAYER_HIT, SPAWNED, SPAWNS, Events, Run, lines_text, quickload, set_god, take_post

# Seconds for the guards to show hostility after the load.
PEACE = 20.0

run = Run("outpost quickload", mods=["outpost-overhaul"])
with run.launch("demorange") as game:
    events = Events()
    set_god(game, True)
    take_post(game, events, run)
    mark = events.mark()
    started = quickload(game)
    run.expect("the quickload starts", started)
    spawned = events.wait(SPAWNED, SPAWNS, mark, 4)
    run.expect("the four guards come back spawned friendly", bool(spawned) and all("friendly" in line for line in spawned),
               lines_text(spawned or events.since(mark, SPAWNED)))
    run.expect("none is spawned hostile", not [line for line in events.since(mark, SPAWNED) if "hostile" in line])
    run.expect("god mode is off, so a hit on the player would show", not set_god(game, False))
    time.sleep(PEACE)
    hits = events.since(mark, PLAYER_HIT)
    run.expect(f"no hit on the player in {PEACE:.0f} s", not hits, lines_text(hits))
    set_god(game, True)
run.finish()
