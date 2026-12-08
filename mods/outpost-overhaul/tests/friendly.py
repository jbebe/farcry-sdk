"""A taken post's guards come back on the player's side and keep their faction. After the post is taken and its
sector unloaded and loaded again, the four guards spawn friendly. With god mode off, so that a hit would show,
they leave the player alone while he stands in plain sight, runs into one of them and fires a burst into the
ground beside them. A soldier of their faction spawned 20 m from them is no enemy of theirs; god mode is on for
him, as he is the player's.
"""

import time

from outpost import (DIED, NEAR, PLAYER_HIT, SPAWNED, Events, Run, aim_at, alive, armed_at_friendly_post, blue_at_guards,
                     first_living, lines_text, set_god)

# Seconds the player stands in plain sight, each of his provocations is given, and the soldier of their faction.
PEACE = 30.0
AFTER = 10.0
TOGETHER = 15.0


def unharmed(run, events, mark, label):
    hits = events.since(mark, PLAYER_HIT)
    run.expect(f"{label}: no hit on the player", not hits, lines_text(hits, 2))
    return events.mark()


run = Run("outpost friendly", mods=["outpost-overhaul"])
with run.launch("demorange") as game:
    events = Events()
    mark, health = armed_at_friendly_post(game, events, run)
    spawned = events.since(mark, SPAWNED)
    run.expect("the four guards spawn friendly", len(spawned) >= 4 and all("friendly" in line for line in spawned),
               lines_text(spawned))
    target = first_living(game)
    run.expect("guards outlive their spawn to be watched", target is not None, str(health))

    if target is not None:
        guard = target[0]
        run.expect("god mode is off, so a hit on the player would show", not set_god(game, False))
        before = alive(game)
        start = mark = events.mark()
        time.sleep(PEACE)
        run.shot(game, "the friendly guards")
        mark = unharmed(run, events, mark, f"{PEACE:.0f} s within 25 m in plain sight")

        x, y, z = game.entity(guard)["pos"]
        game.goto(x, y - 2.0, z + 0.3, 0.0)
        aim_at(game, guard)
        game.walk(1.0, 0.0, 2.5)
        time.sleep(AFTER)
        mark = unharmed(run, events, mark, "the player runs into a guard")

        game.goto(*NEAR, 0.0)
        aim_at(game, guard)
        game.look(game.state()["camera"]["yaw"] + 25.0, -8.0)
        game.fire(1.2)
        time.sleep(AFTER)
        mark = unharmed(run, events, mark, "a burst into the ground beside them")
        run.expect("no guard was lost or hurt in the peace", alive(game) == before,
                   f"health {before} -> {alive(game)}; deaths {lines_text(events.since(start, DIED), 4)}")

        set_god(game, True)
        result = blue_at_guards(game, events, TOGETHER)
        run.expect("a soldier of their faction lived through his spawn to stand by the guards", result is not None)
        if result is not None:
            was, now = result["guards"].split(" -> ")
            run.expect("the guards and a soldier of their faction leave each other alone",
                       result["blue"] > 0 and was == now, str(result))
run.finish()
