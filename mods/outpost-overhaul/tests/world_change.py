"""The plugin across a change of world: with the post taken, `GameChangeWorld` loads the range again, as the bus
loads the other world; the guards come back reported by the plugin, no patrol is reported on foot while its
walkers are out, and nothing fails in fcse.log. Which side the post is on afterwards is noted, not checked. God
mode is on throughout.
"""

import time

from outpost import (NEAR, SPAWNED, SPAWNS, Events, Run, alive, eventually, foot_rule_violations, go, lines_text,
                     set_god, take_post)

WORLD_CHANGE = 'GameChangeWorld("testrange", "2054037628277228842")'
# Seconds for the change to start, and in the loaded world before the game quits.
STARTS = 15.0
AFTER = 20.0

run = Run("outpost world change", mods=["outpost-overhaul"])
with run.launch("demorange") as game:
    events = Events()
    set_god(game, True)
    take_post(game, events, run)
    mark = events.mark()
    game.lua(WORLD_CHANGE)
    run.expect("the world change starts", bool(eventually(lambda: not game.state()["ready"], STARTS)))
    game.wait_ready()
    go(game, NEAR)
    spawned = events.wait(SPAWNED, SPAWNS, mark, 4)
    run.expect("the guards come back in the loaded world", bool(spawned),
               lines_text(spawned or events.since(mark, SPAWNED)))
    run.note(f"the post's side after the change: {sorted({line.rsplit(' ', 1)[1] for line in spawned or []})}")
    time.sleep(AFTER)
    run.expect("guards stand at the post in the loaded world", any(h for h in alive(game)), str(alive(game)))
    again = foot_rule_violations(events.poll())
    run.expect("no `on foot` line for a ghost whose walkers are out", not again, lines_text(again, 4))
run.finish()
