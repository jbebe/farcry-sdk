"""Road patrols that come out as civilians (FootShare 0, CivilianShare 100), on the test range. A ghost whose
walkers went with the player stays in for 120 s, so the test waits that out. Each patrol then comes out as one
or two civilians in a Wrangler, a Datsun or a big truck; they drive the loop past the hostile guard post, and
nobody is hurt: not they, not a guard, and the player not by them. The player then stands 8 m beside the road
where it comes nearest the post, and a car that passes sounds its horn. God mode is on throughout: the post is
hostile, and a hit on the player is logged with its attacker all the same.
"""

import math
import time

from outpost import (CIVILIANS, DIED, GROUND, HORN, NEAR, PLAYER_HIT, SOLDIER_HIT, Events, Run, alive, civilians_out,
                     kill_guards, lines_text, riders_state, set_god)

TRUCK = "vehicle.Land.BigTruck"
VEHICLES = {"vehicle.Land.JeepWrangler", "vehicle.Land.Datsun", TRUCK}
# Seconds of the watch of a lap, between two looks, for a car to pass the player by the road, and after its horn.
LAP = 60.0
LOOK = 3.0
PASSES = 90.0
AFTER = 4.0
# Metres a rider must travel to count as driving, and beside the road the player stands for the horn.
DRIVEN = 100.0
BESIDE = 8.0


run = Run("outpost civilians", mods=["outpost-overhaul"])
with run.launch("demorange") as game:
    events = Events()
    set_god(game, True)
    mark, riders = civilians_out(game, events, run)
    patrols = [CIVILIANS.search(line).groups() for line in events.since(mark, CIVILIANS)]
    run.expect("each has one or two people in a Wrangler, a Datsun or a big truck",
               bool(patrols) and all(count in "12" and vehicle in VEHICLES for _, count, vehicle in patrols), str(patrols))
    first = riders_state(game, riders)
    people = [r for r in riders if first[r] is not None and first[r][0] is not None]
    run.expect("their people are in the world, alive", bool(people) and all(first[r][0] > 0 for r in people),
               str({r[-5:]: first[r] and first[r][0] for r in riders}))

    guards = alive(game)
    travel = {r: 0.0 for r in people}
    last = {r: first[r][1] for r in people}
    nearest = None
    start = time.monotonic()
    while time.monotonic() - start < LAP:
        time.sleep(LOOK)
        for rider, state in riders_state(game, people).items():
            if state is None:
                continue
            travel[rider] += math.dist(state[1][:2], last[rider][:2])
            last[rider] = state[1]
            apart = math.dist(state[1][:2], NEAR[:2])
            if nearest is None or apart < nearest[0]:
                nearest = (apart, state[1])
    run.expect(f"they drive: {DRIVEN:.0f} m or more in {LAP:.0f} s", any(d >= DRIVEN for d in travel.values()),
               str({r[-5:]: round(d) for r, d in travel.items()}))
    now = riders_state(game, people)
    run.expect("no civilian is hurt", all(now[r] is not None and now[r][0] == first[r][0] for r in people),
               str({r[-5:]: now[r] and now[r][0] for r in people}))
    run.expect("no guard is hurt", alive(game) == guards, f"{guards} -> {alive(game)}")
    fights = events.since(mark, DIED) + events.since(mark, SOLDIER_HIT)
    run.expect("no soldier is hit and none dies", not fights, lines_text(fights, 4))

    if nearest is not None:
        # The guards go first: they shoot at the player, and a car passing him would be in their fire.
        kill_guards(game)
        apart, spot = nearest
        towards = [(NEAR[i] - spot[i]) / max(apart, 1.0) for i in range(2)]
        mark_horn = events.mark()
        game.goto(spot[0] + towards[0] * BESIDE, spot[1] + towards[1] * BESIDE, GROUND + 0.5, 0.0)
        horn = events.wait(HORN, PASSES, mark_horn)
        run.expect("a civilian car passing 8 m off sounds its horn", bool(horn) and "honks" in horn[0],
                   lines_text(horn or []))
        vehicles = {ghost: vehicle for ghost, _, vehicle in patrols}
        run.note(f"horns from: {[vehicles.get(HORN.search(line).group(1)) for line in horn or []]}")
        run.shot(game, "a civilian car passing")
        time.sleep(AFTER)
        now = riders_state(game, people)
        run.expect("and drives on, its people unhurt", all(now[r] is not None and now[r][0] == first[r][0] for r in people),
                   str({r[-5:]: now[r] and now[r][0] for r in people}))
    theirs = {f"{int(r) & 0xFFFFFFFF:08X}" for r in riders}
    hits = [line for line in events.since(mark, PLAYER_HIT) if line.split(" by ")[-1].split()[0] in theirs]
    run.expect("no hit on the player by a civilian", not hits, lines_text(hits, 2))
run.finish()
