"""Shooting a friendly guard dead turns the post hostile: his health drops under the player's shots, the post is
reported betrayed, the surviving guards attack the player, and the post is not taken again from the same
garrison. God mode is off for the betrayal, and the test asserts on fcse.log that it is; it goes on at the first
hit on the player.
"""

import time

from outpost import (BETRAYED, NEAR, PLAYER_HIT, SOLDIER_HIT, TAKEN, Events, Run, alive, armed_at_friendly_post,
                     betray, first_living, kill_guards, lines_text, set_god)

# Seconds the surviving guards are given to hit the player.
WATCH = 90.0
# 10 m south of the marker.
CLOSE = (416.0, 150.0, 16.5)

run = Run("outpost betray", mods=["outpost-overhaul"])
with run.launch("demorange") as game:
    events = Events()
    mark, health = armed_at_friendly_post(game, events, run)
    target = first_living(game)
    run.expect("friendly guards are alive to shoot", target is not None, str(health))
    if target is not None:
        run.expect("god mode is off", not set_god(game, False))
        mark, shots, start = betray(game, events)
        run.note(f"{len(shots)} bursts left the guard's health at {sorted(set(shots), reverse=True)}")
        run.expect("the guard's health dropped under the player's shots", bool(shots) and min(shots) < start,
                   f"{start} -> {min(shots) if shots else None}")
        run.note(f"soldier hit lines: {lines_text(events.since(mark, SOLDIER_HIT), 3)}")
        betrayed = events.wait(BETRAYED, 5.0, mark)
        run.expect("the post is reported betrayed once he is dead", bool(betrayed), lines_text(betrayed or []))
        survivors = [h for h in alive(game) if h is not None and h > 0]
        run.expect("guards survive to be watched", bool(survivors), str(alive(game)))
        if survivors:
            # The player stands in the open, 10 m south of the marker; god mode goes on at the first hit on him.
            game.goto(*CLOSE, 0.0)
            hit = events.wait(PLAYER_HIT, WATCH, mark)
            if hit:
                set_god(game, True)
            hits = events.since(mark, PLAYER_HIT)
            run.expect("the surviving guards attack the player", bool(hits), lines_text(hits, 2))
        set_god(game, True)
        kill_guards(game)
        game.goto(*NEAR, 0.0)
        mark = events.mark()
        time.sleep(10.0)
        run.expect("the betrayed post is not taken from the same garrison", not events.since(mark, TAKEN),
                   lines_text(events.since(mark, TAKEN)))
run.finish()
