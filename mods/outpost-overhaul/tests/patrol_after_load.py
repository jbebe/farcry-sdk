"""Whether a road patrol comes out again after a quickload: `patrol_after_load.py [case]`. Cases: foot (FootShare
100, walkers alive when the game is saved), car (FootShare 0, a car patrol real when it is saved) and ghost (both
patrols ghosts when it is saved, the player far away); with no case, each in a process of its own. After the load
the player stands 20 m south of the post, 156 m from both patrols' starts, where the engine lets a ghost come out,
and the test watches for up to four minutes: an `on foot` line for walkers, a soldier other than a guard in sight()
for a car crew. The save is deleted when the game closes. God mode is on throughout.
"""

import re
import subprocess
import sys
import time

CASES = ("foot", "car", "ghost")

# Before the harness is imported, whose watchdog would end a run of all three.
if len(sys.argv) < 2:
    codes = [subprocess.run([sys.executable, __file__, case]).returncode for case in CASES]
    # A failure outweighs a skip, a skip pictures waiting for approval.
    sys.exit(next((code for code in (1, 3, 4) if code in codes), max(codes)))

from outpost import (NEAR, ON_FOOT, Events, GameError, Run, crew_in_sight, eventually, foot_rule_violations, go,
                     go_far, lines_text, quickload, set_god)

# Seconds the patrols are given to come out before the save, and to be watched after the load.
WARM = 15.0
WATCH = 300.0

case = sys.argv[1]
run = Run(f"outpost patrols after a load, {case}", mods=["outpost-overhaul"])
with run.launch("demorange") as game:
    events = Events()
    game.setting("OutpostOverhaul", "FootShare", 0 if case == "car" else 100)
    game.setting("OutpostOverhaul", "CivilianShare", 0)
    set_god(game, True)
    go_far(game)
    if case != "ghost":
        mark = events.mark()
        go(game, NEAR)
        first = events.wait(ON_FOOT, 30.0, mark, 1) if case == "foot" else None
        run.note(f"before the save, {WARM:.0f} s after the patrols came out: {lines_text(first or [])}")
        time.sleep(WARM)
    else:
        run.note("before the save the player is on the far side and both patrols are ghosts")
    run.expect("the quickload starts", quickload(game))
    mark = events.mark()
    if case == "ghost":
        go(game, NEAR)
    game.sight()
    start = time.monotonic()

    def came_out():
        if case != "car":
            return events.since(mark, ON_FOOT)
        try:
            return crew_in_sight(game)
        except GameError:
            return None

    found = eventually(came_out, WATCH, interval=1.0)
    waited = time.monotonic() - start
    run.note(f"the player stood at {[round(v) for v in game.state()['pos'][:2]]}; "
             + (f"a patrol came out {waited:.0f} s after the load: {found if case == 'car' else lines_text(found)}"
                if found else f"no patrol came out in {WATCH:.0f} s"))
    patrol_lines = events.since(mark, re.compile(r"patrol \d+ (on foot|walkers gone)"))
    run.note(f"patrol lines after the load: {lines_text(patrol_lines, 6)}")
    if found:
        run.shot(game, "the patrol after the load")
    again = foot_rule_violations(events.poll())
    run.expect("no `on foot` line for a ghost whose walkers are out", not again, lines_text(again, 4))
run.finish()
