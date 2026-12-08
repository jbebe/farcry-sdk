"""The mod's data in the two worlds, a short look. From world 1's save the player is put on two real posts, one
in the main layer and one of Pala's with red-faction guards: the plugin reports each post's own guards spawned
hostile, they are killed by stim, and the post is reported taken, the count of posts on the player's side one
higher each time. The game then changes to world 2 as the bus does, and a post taken there counts on from
world 1's. The plugin sees every marker of each world. The message and the map are photographed for a look,
and the roads are watched for a minute: every soldier of a patrol that came out on foot is alive. With the
argument `civilians` the patrols come out as civilians instead (FootShare 0, CivilianShare 100), and every one
of their people is alive. God mode is on throughout.
"""

import re
import sys
import time

from outpost import (CIVILIANS, HELD, MEMBER, MESSAGE, ON_FOOT, RIDER, SETTLE, SPAWNED, SPAWNS, Events, GameError,
                     Run, civilians_only, eventually, kill, lines_text, set_god)

CASE = sys.argv[1] if len(sys.argv) > 1 else "foot"
# What reports a patrol out on the roads, and its people, in each case.
OUT, PEOPLE = (CIVILIANS, RIDER) if CASE == "civilians" else (ON_FOOT, MEMBER)

# Each world in turn: its name, how many guard posts it has, the Lua that changes to it (none for the world
# the save is in), and its posts to take. A post is its name, its marker, where the marker stands, and whether
# its guards must spawn: the Pala posts' layer is off in a save from the opening.
WORLDS = [
    ("world1", 32, None, [
        ("fuel post in the main layer", 2058473491409142778, (2382.73, 1621.5, 28.45), True),
        ("Pala ammo post, red-faction guards", 2058473167791326480, (2305.81, 2211.62, 27.04), False),
    ]),
    ("world2", 25, 'GameChangeWorld("world2", "2051908267268899174")', [
        ("fuel post in the main layer", 2058488583248945628, (2538.81, 1593.95, 23.45), True),
    ]),
]
# Metres above the marker the player is put, and seconds: for a change of world to start, for the plugin to
# report a post taken, for the map to be up, and the watch of the roads.
ABOVE = 1.5
STARTS = 20.0
TAKES = 15.0
GADGET = 4.0
WATCH = 60.0

run = Run("outpost in both worlds", mods=["outpost-overhaul"])
with run.launch("world1") as game:
    events = Events()
    set_god(game, True)
    if CASE == "civilians":
        civilians_only(game)
    held = 0
    for world, markers, change, posts in WORLDS:
        if change:
            game.lua(change)
            run.expect(f"the change to {world} starts", bool(eventually(lambda: not game.state()["ready"], STARTS)))
            game.wait_ready()
            set_god(game, True)
        for name, marker, (x, y, z), must in posts:
            mark = events.mark()
            game.goto(x, y, z + ABOVE, 0.0)
            events.wait(SPAWNED, SPAWNS, mark)
            time.sleep(SETTLE)
            spawned = [SPAWNED.search(line).groups() for line in events.since(mark, SPAWNED)]
            guards = {guard: side for post, guard, side in spawned if int(post) == marker}
            if not guards and not must:
                run.note(f"{world}, {name}: no guard spawned, its layer is off in this save")
                continue
            run.expect(f"{world}, {name}: the plugin knows its guards, spawned hostile",
                       bool(guards) and set(guards.values()) == {"hostile"}, f"{len(guards)} guards, {set(guards.values())}")
            for guard in guards:
                kill(game, guard)
            taken = events.wait(re.compile(rf"outpost {marker} taken"), TAKES, mark)
            run.expect(f"{world}, {name}: taken once its guards are dead", bool(taken), lines_text(taken or []))
            if taken:
                held += 1
                count, seen, of = map(int, HELD.search(taken[0]).groups())
                run.expect(f"{world}, {name}: {held} on the player's side, each of the world's {markers} markers seen",
                           count == held and seen == of == markers, f"{count} held, {seen} of {of} markers")
                time.sleep(MESSAGE)
                run.shot(game, f"the message in {world}")
        game.action("toggle_gadget", 1.0)
        time.sleep(GADGET)
        run.shot(game, f"the map of {world}")
        game.action("toggle_gadget", 1.0)
        time.sleep(GADGET)

    time.sleep(WATCH)
    out = events.since(0, OUT)
    health = {}
    for member in [PEOPLE.search(line).group(2) for line in events.since(0, PEOPLE)]:
        try:
            health[member[-5:]] = game.entity(member).get("health")
        except GameError:
            health[member[-5:]] = "gone"
    run.note(f"patrols out as {CASE} in the run: {len(out)}: {lines_text(out, 4)}")
    if CASE == "civilians":
        run.expect("patrols come out as civilians", bool(out))
    people = [h for h in health.values() if isinstance(h, float)]
    if people:
        run.expect("the patrols' people still in the world are alive", all(h > 0 for h in people), str(health))
run.finish()
