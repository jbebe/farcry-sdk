"""A post taken after a save is hostile again once that save is loaded. On the test range the game is
quicksaved with the player 20 m from the four hostile guards, they are killed and the post is taken, and the
save is loaded: the guards come back spawned hostile and the post is not taken a second time. The save is
deleted when the game closes. God mode is on throughout.
"""

from outpost import (NEAR, SPAWNED, SPAWNS, TAKEN, TAKES, Events, Run, kill_guards, lines_text, quickload, stage,
                     untaken)

run = Run("outpost load before the fight", mods=["outpost-overhaul"])
with run.launch("demorange") as game:
    events = Events()
    mark, _ = stage(game, events, run, NEAR, 4)
    game.quicksave()
    kill_guards(game)
    taken = events.wait(TAKEN, TAKES, mark)
    run.expect("the post is taken after the save", bool(taken), lines_text(taken or []))

    mark = events.mark()
    run.expect("the load of the save starts", quickload(game, save=False))
    spawned = events.wait(SPAWNED, SPAWNS, mark, 4)
    run.expect("the four guards come back spawned hostile", bool(spawned) and all("hostile" in line for line in spawned),
               lines_text(spawned or events.since(mark, SPAWNED)))
    again = untaken(events, mark)
    run.expect("the post is not taken a second time", not again, lines_text(again))
run.finish()
