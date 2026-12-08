"""The range's road patrols driven as soldiers' cars (FootShare 0, CivilianShare 0): the player stands 20 m
south of the guard post, the sector is unloaded and loaded again so both ghost patrols come out with the
settings in force, and for a few
minutes every soldier the game reports as seeing the player is followed: where the crew goes along the loop,
how many men it shows, what happens at the post 30 m from the road. A picture is taken whenever a soldier
that is not a guard is within 60 m. The crews and the guards are one faction: no soldier shoots another. A
car that chases the player may run a guard over on the way, as a stock patrol does; that is noted. God mode is
on throughout, so the player hurts nobody and nobody is lost to a fight with him.
"""

import time

from outpost import (DIED, NEAR, SOLDIER_HIT, Events, GameError, Run, alive, crew_in_sight, go, go_far, lines_text,
                     set_god)

# Seconds the patrols are watched, between two looks, between two pictures, and the most pictures.
WATCH = 240.0
LOOK = 1.0
PICTURE_GAP = 12.0
PICTURES = 6
# A picture is worth taking when a crew member is this many metres from the player.
NEAR_PLAYER = 60.0
# A death by a Crush stim: a car's hit.
CRUSHED = "stim type 4 "

run = Run("outpost patrol car", mods=["outpost-overhaul"])
with run.launch("demorange") as game:
    events = Events()
    game.setting("OutpostOverhaul", "FootShare", 0)
    game.setting("OutpostOverhaul", "CivilianShare", 0)
    set_god(game, True)
    go_far(game, run)
    mark = events.mark()
    go(game, NEAR)
    run.note(f"guards at the start: {alive(game)}")
    start = time.monotonic()
    taken = 0.0
    shots = 0
    tracks = {}
    while time.monotonic() - start < WATCH:
        try:
            crew = crew_in_sight(game)
        except GameError:
            crew = []
        now = time.monotonic() - start
        for soldier in crew:
            tracks.setdefault(round(soldier["pos"][0] / 40), []).append((round(now), soldier["pos"][:2]))
        if crew and shots < PICTURES and now - taken >= PICTURE_GAP and min(s["distance"] for s in crew) < NEAR_PLAYER:
            run.shot(game, f"{len(crew)} soldiers reported at {int(now)} s, nearest {min(s['distance'] for s in crew):.0f} m")
            run.note(f"{int(now)} s: crew in sight {[(round(s['pos'][0]), round(s['pos'][1])) for s in crew]}")
            shots += 1
            taken = now
        time.sleep(LOOK)
    lines = events.since(mark, DIED) + events.since(mark, SOLDIER_HIT)
    run.note(f"guards at the end: {alive(game)}; the log's fight lines: {len(lines)}: {lines_text(sorted(lines), 8)}")
    run.note(f"sightings of crew by x column (x/40): " + "; ".join(f"{k}: {len(v)} first {v[0]} last {v[-1]}" for k, v in sorted(tracks.items())))
    run.expect("a soldier other than a guard is reported seeing the player", bool(tracks))
    run_over = [line for line in lines if CRUSHED in line]
    run.note(f"soldiers run over by a car: {len(run_over)}: {lines_text(run_over, 4)}")
    shot = [line for line in lines if CRUSHED not in line]
    run.expect("no soldier shoots another: the crews and the guards are one faction", not shot,
               lines_text(sorted(shot), 4))
run.finish()
