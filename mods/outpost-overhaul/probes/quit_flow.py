"""The longer after-load flow that crashed on quit, in the setups that tell whose crash it is: `CASE` in the
environment is A (FootShare 100, walkers out at quit), B (FootShare 0, car patrols out), C (no Outpost DLL; six
stock soldiers spawned where the walkers would be), D (as A, every walker and patrol point removed by Lua two
seconds before the quit) or E (as A, the player walks far away first so the walkers unload).
The flow: god mode on, the player goes to the far side and back to the post, waits for the patrols, quicksaves,
quickloads, waits for the walkers (or spawns the soldiers) and 20 s more, does the case's last step, and quits.
About 70 s, and 3 to 4 minutes when the walkers are waited for. Prints the seconds from launch to quit, the soldiers alive at quit and the deaths logged.
A probe for the quit crash of issue #99, not a test: the crash comes on some quits only.
"""

import os
import re
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tests"))
from outpost import (ENEMY, GROUND, MEMBER, NEAR, ON_FOOT, WALKERS_GONE, Events, GameError, Run, go, go_far,  # noqa: E402
                     quickload, remove, set_god)

CASE = os.environ["CASE"]
# Every soldier's death in the log, the player's kills too.
ANY_DEATH = re.compile(r"soldier \w+ died")
# Seconds the patrols walk after the load, and the places the walkers would come out at.
WALK = 20.0
# Seconds the walkers are waited for after the load: a ghost whose walkers were lost to the load stays in 120 s.
COME_OUT = 140.0
# Seconds more the game is let run with the walkers out before the quit, for the soak runs.
SOAK = float(os.environ.get("SOAK", "0"))
STARTS = [(492.0, 325.0), (392.0, 295.0)]


def alive_count(game, entities):
    count = 0
    for entity in entities:
        try:
            health = game.entity(entity).get("health")
        except GameError:
            continue
        count += health is not None and health > 0
    return count


started = time.monotonic()
run = Run(f"quit flow, {CASE}", mods=[] if CASE == "C" else ["outpost-overhaul"])
with run.launch("demorange") as game:
    events = Events()
    if CASE != "C":
        game.setting("OutpostOverhaul", "FootShare", 0 if CASE == "B" else 100)
    set_god(game, True)
    go_far(game)
    mark = events.mark()
    go(game, NEAR)
    if CASE != "C":
        events.wait(ON_FOOT, 20.0, mark, 1) if CASE != "B" else time.sleep(10.0)
    time.sleep(10.0)
    # The walkers come out as the world loads, before the game reports it ready: the mark is taken first.
    mark = events.mark()
    saved_at = time.strftime("%H:%M:%S")
    quickload(game)
    members = []
    soldiers = []
    if CASE == "C":
        # Without the plugin the walkers' moment is the same wait the other cases make for them.
        time.sleep(COME_OUT)
        for x, y in STARTS * 3:
            soldiers.append(game.spawn(ENEMY, x, y, GROUND + 0.5, 0.0))
    elif CASE != "B":
        events.wait(ON_FOOT, COME_OUT, mark, 1)
        time.sleep(1.0)
        members = [MEMBER.search(line).group(2) for line in events.since(mark, MEMBER)]
        soldiers = members
    time.sleep(WALK + SOAK)
    if CASE == "D":
        remove(game, *members)
        time.sleep(2.0)
    elif CASE == "E":
        go_far(game)
        events.wait(WALKERS_GONE, 30.0, mark, 1)
        time.sleep(3.0)
    present = alive_count(game, set(soldiers))
    if CASE == "B":
        present = len([s for s in game.sight() if abs(s["pos"][0] - 416.0) + abs(s["pos"][1] - 160.0) > 30.0])
    deaths = len(events.since(mark, ANY_DEATH))
    everything = events.poll()
    lines = [line for line in everything if ON_FOOT.search(line) or MEMBER.search(line) or WALKERS_GONE.search(line)]
    run.note(f"RESULT case {CASE}: alive at quit {present} (members/spawned {len(set(soldiers))}), deaths {deaths}, "
             f"on foot lines {len([l for l in lines if ON_FOOT.search(l)])}, member lines "
             f"{len([l for l in lines if MEMBER.search(l)])}, walkers gone lines {len([l for l in lines if WALKERS_GONE.search(l)])}, "
             f"seconds from launch to quit {time.monotonic() - started:.0f}")
    run.note(f"quicksave and quickload at {saved_at}, first log line {everything[0][:12] if everything else None}")
    run.note("patrol lines: " + " | ".join(re.sub(r"\[\w+\] ", "", l)[:60] for l in lines if not MEMBER.search(l)))
run.finish()
