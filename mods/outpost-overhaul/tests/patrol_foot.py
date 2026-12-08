"""The range's road patrols walked (FootShare 100). The patrols that come out as the range starts go with their
sector once the player is far away, and the plugin says `walkers gone`; a ghost it said that of stays in for
120 s before it comes out again. The plugin reports each patrol that comes out on foot and its members; the
soldiers among them are alive a few seconds after the spawn, stand on the ground and walk, and while they live
their ghost does not come out a second time. The walkers and the guards are one faction: nobody dies. God mode
is on throughout, so the player hurts nobody and nobody is lost to a fight with him.
"""

import math
import re
import time

from outpost import (DIED, GROUND, MEMBER, NEAR, ON_FOOT, WALKERS_GONE, Events, GameError, Run, alive,
                     foot_rule_violations, go, go_far, lines_text, set_god)

CLOCK = re.compile(r"^(\d+):(\d+):(\d+\.\d+)")
# Seconds the plugin keeps a ghost in after its walkers are gone, the time past that a ghost is given to come
# out, and the time the second ghost is given after the first.
HOLD = 120.0
LATE = 50.0
SECOND = 20.0
# Seconds after a spawn before the first look, between looks, and the watch with the walkers alive.
SETTLE = 4.0
LOOK = 15.0
WATCH = 90.0
# The ground is held to this many metres, and a walk is counted from this many metres of travel.
FLAT = 0.4
WALKED = 15.0


def clock(line):
    """The second of the day a combat log line was written at."""
    hours, minutes, seconds = CLOCK.match(line).groups()
    return int(hours) * 3600 + int(minutes) * 60 + float(seconds)


def look(game, entities):
    """Each entity's health (None for one without) and position, or None for one the world does not hold."""
    found = {}
    for entity in entities:
        try:
            state = game.entity(entity)
            found[entity] = (state.get("health"), state["pos"])
        except GameError:
            found[entity] = None
    return found


run = Run("outpost patrol foot", mods=["outpost-overhaul"])
with run.launch("demorange") as game:
    events = Events()
    game.setting("OutpostOverhaul", "FootShare", 100)
    set_god(game, True)
    go_far(game, run)
    # The patrols that came out as the range started are gone with their sector.
    gone = {WALKERS_GONE.search(line).group(1): clock(line) for line in events.wait(WALKERS_GONE, 10.0) or []}
    run.note(f"ghosts whose walkers went as the player left: {len(gone)}")
    mark = events.mark()
    go(game, NEAR)
    events.wait(ON_FOOT, HOLD + LATE, mark)
    on_foot = events.wait(ON_FOOT, SECOND, mark, 2) or events.since(mark, ON_FOOT)
    run.expect("a patrol is reported on foot", bool(on_foot), lines_text(on_foot))
    held = {ghost[-3:]: round(clock(line) - gone[ghost], 1)
            for line in on_foot for ghost in [ON_FOOT.search(line).group(1)] if ghost in gone}
    if held:
        run.expect(f"a ghost comes out again {HOLD:.0f} s after `walkers gone`, not before",
                   all(seconds >= HOLD - 1 for seconds in held.values()), str(held))
    members = {}
    for line in events.since(mark, MEMBER):
        ghost, entity = MEMBER.search(line).groups()
        members.setdefault(ghost, []).append(entity)
    run.note("members per patrol: " + ", ".join(f"{ghost[-3:]}: {len(found)}" for ghost, found in members.items()))
    run.expect("no patrol has more than 8 members", all(len(found) <= 8 for found in members.values()),
               str({ghost[-3:]: len(found) for ghost, found in members.items()}))
    everyone = [entity for found in members.values() for entity in found]

    time.sleep(SETTLE)
    first = look(game, everyone)
    soldiers = [entity for entity, state in first.items() if state is not None and state[0] is not None]
    run.expect(f"the soldiers are alive {SETTLE:.0f} s after the spawn",
               bool(soldiers) and all(first[e][0] > 0 for e in soldiers), str({e[-5:]: first[e][0] for e in soldiers}))
    run.expect("they stand on the ground", bool(soldiers) and all(abs(first[e][1][2] - GROUND) < FLAT for e in soldiers),
               str({e[-5:]: round(first[e][1][2], 2) for e in soldiers}))

    start = time.monotonic()
    travel = {e: 0.0 for e in soldiers}
    last = {e: first[e][1] for e in soldiers}
    while time.monotonic() - start < WATCH:
        time.sleep(LOOK)
        current = look(game, soldiers)
        for entity, state in current.items():
            if state is not None:
                travel[entity] += math.dist(state[1][:2], last[entity][:2])
                last[entity] = state[1]
        living = sum(state is not None and state[0] > 0 for state in current.values())
        run.note(f"{int(time.monotonic() - start)} s: {living} of {len(soldiers)} walkers alive; guards {alive(game)}")
    run.expect("they walk", sum(distance >= WALKED for distance in travel.values()) >= 1,
               str({e[-5:]: round(d) for e, d in travel.items()}))
    again = foot_rule_violations(events.poll())
    run.expect("no `on foot` line for a ghost whose walkers are out", not again, lines_text(again, 4))
    deaths = events.since(mark, DIED)
    run.expect("nobody dies: the walkers and the guards are one faction", not deaths, lines_text(deaths, 6))
run.finish()
