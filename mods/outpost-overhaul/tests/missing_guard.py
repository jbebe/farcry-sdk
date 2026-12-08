"""A guard the engine took out of the world alive holds his post no longer, as happens in the worlds to one who
is in a neighbouring sector when it unloads. On the test range, with the player 65 m off: the four guards are
removed alive, and the empty post is not taken, as nobody died. One guard is killed and the player leaves until
the rest unload, then is put straight back inside: the post is not taken before its garrison is back. One guard
is removed alive and the other three killed: the post is taken once the player steps inside.
"""

import time

from outpost import (GUARDS, LEFT, NEAR, OUTSIDE, SPAWNED, SPAWNS, TAKEN, TAKES, Events, Run, alive, go, go_far,
                     kill, lines_text, remove, remove_patrols, stage, untaken)

# Seconds for the plugin to report a guard out of the world.
LEAVES = 5.0

run = Run("outpost missing guard", mods=["outpost-overhaul"])
with run.launch("demorange") as game:
    events = Events()
    remove_patrols(game)

    mark, _ = stage(game, events, run, OUTSIDE, 4)
    remove(game, *GUARDS)
    left = events.wait(LEFT, LEAVES, mark, 4)
    run.expect("four guards removed alive are reported out of the world", bool(left), lines_text(events.since(mark, LEFT)))
    go(game, NEAR)
    taken = untaken(events, mark)
    run.expect("a post nobody died at is not taken", not taken, lines_text(taken))

    mark, _ = stage(game, events, run, OUTSIDE, 4)
    kill(game, GUARDS[0])
    time.sleep(2.0)
    unloaded = go_far(game)
    left = events.wait(LEFT, LEAVES, mark, 3)
    run.expect("with one guard dead the rest unload alive", unloaded and bool(left),
               lines_text(events.since(mark, LEFT)))
    mark = events.mark()
    go(game, NEAR)
    back = events.wait(SPAWNED, SPAWNS, mark, 4)
    taken = untaken(events, mark)
    run.expect("the garrison is back, hostile, around the player put straight inside",
               bool(back) and all("hostile" in line for line in back), lines_text(events.since(mark, SPAWNED)))
    run.expect("and the post was not taken before it was", not taken, lines_text(taken))

    mark = events.mark()
    go(game, OUTSIDE)
    run.expect("the four are alive with the player 65 m off again", all(h is not None and h > 0 for h in alive(game)),
               str(alive(game)))
    remove(game, GUARDS[0])
    left = events.wait(LEFT, LEAVES, mark)
    run.expect("one guard removed alive is reported out of the world", bool(left), lines_text(left or []))
    for guard in GUARDS[1:]:
        kill(game, guard)
    time.sleep(2.0)
    health = alive(game)
    run.expect("he has no entity and the other three are dead",
               health[0] is None and all(h is not None and h <= 0 for h in health[1:]), str(health))
    go(game, NEAR)
    taken = events.wait(TAKEN, TAKES, mark)
    run.expect("the post is taken with him missing", bool(taken), lines_text(taken or []))
run.finish()
