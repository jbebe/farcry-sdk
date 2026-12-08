"""A friendly post turns hostile again after ResetDays in-game days without the player within 50 m. ResetDays
is 1, the post is taken, the player goes to the far side so the guards unload, and the clock is run fast
through a day with the console's env_TimeScale, which counts a day each time it passes midnight. The post is
reported reverted, and its guards spawn hostile when the player comes back. God mode is on throughout.
"""

import time

from outpost import NEAR, REVERTED, SPAWNED, SPAWNS, TAKEN, Events, Run, go, go_far, lines_text, set_god, take_post

# The time scale that carries the clock through a day in about half a minute of play, the seconds the
# revert is given, and the scale to put back.
FAST = 3000
REVERT = 120.0
NORMAL = 1

run = Run("outpost revert", mods=["outpost-overhaul"])
with run.launch("demorange") as game:
    events = Events()
    game.setting("OutpostOverhaul", "ResetDays", 1)
    set_god(game, True)
    take_post(game, events, run)
    run.expect("the guards' sector is unloaded", go_far(game), "")
    mark = events.mark()
    game.console(f"env_TimeScale {FAST}")
    reverted = events.wait(REVERTED, REVERT, mark)
    game.console(f"env_TimeScale {NORMAL}")
    run.expect("the post is reported reverted after a day away", bool(reverted), lines_text(reverted or []))
    mark = events.mark()
    go(game, NEAR)
    spawned = events.wait(SPAWNED, SPAWNS, mark, 4)
    run.expect("the four guards spawn hostile on the return", bool(spawned) and all("hostile" in line for line in spawned),
               lines_text(spawned or events.since(mark, SPAWNED)))
    time.sleep(3.0)
    run.expect("the post is not taken again at once", not events.since(mark, TAKEN), lines_text(events.since(mark, TAKEN)))
run.finish()
