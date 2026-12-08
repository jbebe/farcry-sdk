"""A hostile guard post is taken once its garrison is dead and the player is within 50 m. On the test range:
the four guards spawn hostile at load; they attack the player, who has god mode off for it; they are then
killed by stim with the player 65 m off, which must not take the post; and the post is taken within seconds
of the player stepping inside.
"""

import time

from outpost import (HELD, MESSAGE, NEAR, OUTSIDE, PLAYER_HIT, SPAWNED, TAKEN, TAKES, Events, Run, alive, go,
                     kill_guards, lines_text, set_god, stage)

# Seconds the guards have to hit a player standing 20 m off.
HITS = 40.0
# Seconds after the kill in which the post must stay untaken with the player outside.
OUTSIDE_WAIT = 8.0

run = Run("outpost take", mods=["outpost-overhaul"])
with run.launch("demorange") as game:
    events = Events()
    time.sleep(2.0)
    spawned = [line for line in events.poll() if SPAWNED.search(line)]
    run.expect("at load the four guards are reported spawned hostile",
               len(spawned) >= 4 and all("hostile" in line for line in spawned), lines_text(spawned))

    mark, health = stage(game, events, run, OUTSIDE, 1)
    spawned = [line for line in events.since(mark, SPAWNED)]
    run.expect("the four guards are spawned hostile again", len(spawned) >= 4 and all("hostile" in line for line in spawned),
               lines_text(spawned))
    run.expect("a guard is alive to attack", any(h is not None and h > 0 for h in health), str(health))
    if any(h is not None and h > 0 for h in health):
        # The one step where the guards shoot the player: god mode off, and the player 20 m off the marker, stepping
        # back out as soon as the first hit is logged.
        run.expect("god mode is off for the attack", not set_god(game, False))
        go(game, NEAR)
        hit = events.wait(PLAYER_HIT, HITS, mark)
        run.expect("the guards attack the player", bool(hit), lines_text(hit or []))
        set_god(game, True)
        go(game, OUTSIDE)
        time.sleep(2.0)
        # Nobody takes damage from here on: the guards are killed by stim.
        mark = events.mark()
        kill_guards(game)
        time.sleep(OUTSIDE_WAIT)
        run.expect("all four guards are dead", all(h is not None and h <= 0 for h in alive(game)),
                   str(alive(game)))
        run.expect("the post is not taken while the player stays 65 m off",
                   not events.since(mark, TAKEN), lines_text(events.since(mark, TAKEN)))
        go(game, NEAR)
        taken = events.wait(TAKEN, TAKES, mark)
        run.expect("the post is taken within seconds of the player stepping inside", bool(taken),
                   lines_text(taken or []))
        if taken:
            held, seen, posts = map(int, HELD.search(taken[0]).groups())
            run.expect("the plugin counts one post on the player's side, every marker of the range seen",
                       held == 1 and seen == posts, f"{held} held, {seen} of {posts} markers")
            time.sleep(MESSAGE)
            run.shot(game, "the message of the post taken")
run.finish()
