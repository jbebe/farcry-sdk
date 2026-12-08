"""A civilian car that is out when the game is saved is one still in a new game process. On the test range
every patrol comes out as civilians (FootShare 0, CivilianShare 100), the game is quicksaved with them on the
road and closed, and a second game loads that save: the plugin reports the civilians the load brings back,
they keep driving the loop without coming at the player, and the hostile post's guards are not hurt. The save
is kept aside while the first game closes and deleted at the end. God mode is on throughout.
"""

import math
import shutil
import tempfile
import time
from pathlib import Path

from outpost import (DIED, GROUPED, RIDER, Events, Run, alive, civilians_out, fc2drive, lines_text, riders_state,
                     set_god)

# Seconds of the watch after the load, and between two looks.
WATCH = 45.0
LOOK = 3.0
# Metres a rider must travel to count as driving, and the nearest a car on the loop comes to the player's spot
# less a margin: one that drives at him ends within 15 m.
DRIVEN = 100.0
KEEPS_OFF = 30.0


def places(game, riders):
    """Each rider's position, without those the world does not hold or that have no health: the cars."""
    return {rider: state[1] for rider, state in riders_state(game, riders).items() if state and state[0] is not None}


run = Run("outpost civilians after a load", mods=["outpost-overhaul"])
aside = Path(tempfile.mkdtemp()) / "civilians.sav"
with run.launch("demorange") as game:
    events = Events()
    set_god(game, True)
    _, riders = civilians_out(game, events, run)
    before = places(game, riders)
    run.expect("civilians are on the road when the game is saved", bool(before), str(len(before)))
    written = game.quicksave()
    shutil.copyfile(written, aside)
    name = written.name

save = fc2drive.save_folder() / name
shutil.copyfile(aside, save)
try:
    with run.launch(name) as game:
        events = Events()
        set_god(game, True)
        back = events.wait(RIDER, GROUPED)
        time.sleep(2.0)
        riders = {RIDER.search(line).group(2) for line in events.since(0, RIDER)}
        run.expect("the plugin knows the civilians the load brings back", bool(back),
                   f"{len(riders)} reported, {len(before)} were on the road")
        guards = alive(game)
        last = places(game, riders)
        travel = {rider: 0.0 for rider in last}
        nearest = None
        start = time.monotonic()
        while time.monotonic() - start < WATCH:
            time.sleep(LOOK)
            player = game.entity()["pos"]
            for rider, spot in places(game, last).items():
                travel[rider] += math.dist(spot[:2], last[rider][:2])
                last[rider] = spot
                apart = math.dist(spot[:2], player[:2])
                nearest = apart if nearest is None else min(nearest, apart)
        run.expect(f"they drive: {DRIVEN:.0f} m or more in {WATCH:.0f} s", any(d >= DRIVEN for d in travel.values()),
                   str({r[-5:]: round(d) for r, d in travel.items()}))
        run.expect(f"and keep {KEEPS_OFF:.0f} m or more from the player", nearest is not None and nearest >= KEEPS_OFF,
                   f"nearest {nearest}")
        deaths = events.since(0, DIED)
        run.expect("no guard is hurt", alive(game) == guards and not deaths, f"{guards} -> {alive(game)}; {lines_text(deaths, 3)}")
finally:
    save.unlink(missing_ok=True)
    shutil.rmtree(aside.parent, ignore_errors=True)
run.finish()
