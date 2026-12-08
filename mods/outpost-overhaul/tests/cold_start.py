"""A post cleared from outside its 50 m and saved is taken in a new game process: the guards are killed with
the player 65 m off, the game is quicksaved and closed, and a second game loads that save. If the load leaves
the dead dead, the post is taken when the player steps in; if it brings guards back alive, the post stays
hostile. The save is kept aside while the first game closes and deleted at the end. God mode is on throughout.
"""

import shutil
import tempfile
import time
from pathlib import Path

from outpost import (NEAR, OUTSIDE, SPAWNED, TAKEN, TAKES, Events, Run, alive, fc2drive, go, kill_guards, lines_text,
                     set_god, stage)

# Seconds for the dead to be counted before the save, and for the loaded world's guards to spawn.
COUNTED = 3.0
SPAWNS_AFTER_LOAD = 10.0

run = Run("outpost cold start", mods=["outpost-overhaul"])
aside = Path(tempfile.mkdtemp()) / "cleared.sav"
with run.launch("demorange") as game:
    events = Events()
    set_god(game, True)
    game.setting("OutpostOverhaul", "FootShare", 0)
    stage(game, events, run, OUTSIDE, 1)
    kill_guards(game)
    time.sleep(COUNTED)
    run.expect("the guards are dead with the player outside the post", not any(h for h in alive(game)), str(alive(game)))
    run.expect("the post is not taken from outside", not events.since(0, TAKEN))
    written = game.quicksave()
    shutil.copyfile(written, aside)
    name = written.name

save = fc2drive.save_folder() / name
shutil.copyfile(aside, save)
try:
    with run.launch(name) as game:
        events = Events()
        set_god(game, True)
        go(game, OUTSIDE)
        time.sleep(SPAWNS_AFTER_LOAD)
        living = [h for h in alive(game) if h]
        run.note(f"after the load: guards {alive(game)}; spawn lines: {lines_text(events.since(0, SPAWNED), 4)}")
        go(game, NEAR)
        taken = events.wait(TAKEN, TAKES)
        if living:
            run.expect("a post whose guards the load brought back stays hostile", not taken, lines_text(taken or []))
        else:
            run.expect("the post cleared before the save is taken in the new game", bool(taken), lines_text(taken or []))
finally:
    save.unlink(missing_ok=True)
    shutil.rmtree(aside.parent, ignore_errors=True)
run.finish()
