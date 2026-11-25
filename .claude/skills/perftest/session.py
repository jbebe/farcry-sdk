"""One perftest session played by script in the session's game copy: the save from 16 October at 16:00,
then a phase for each mod's heaviest work, about 150 s in play, and a quit. Each phase's time goes into
`<session log>.phases.json` beside DevTools' session log, timed from the moment the walk had covered
ALIGN_METRES, which compare.py finds in the log by position. A phase whose mod is not deployed sends
signals nobody hears and plays as the game does without it. Driving has no phase: a spawned car hangs
where it is put and cannot be got into by script.
With --check it writes no session log and takes a picture after each phase instead, for seeing that
the route is the one meant.

    python -I session.py [--check]
"""

import argparse
import json
import math
import sys
import time
from contextlib import contextmanager
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "tools" / "fc2drive"))
from fc2drive import GUN_DRAW, GameError, Run, eventually, install, launch

SAVE = "39532284313.sav"
HOUR = 16
WALK_METRES = 40.0
WALK_TIMEOUT = 30.0
ALIGN_METRES = 2.0
TURN_SECONDS = 1.5
# Seconds held still after the load, so the route starts past compare.py's settle time.
SETTLE = 8.0
# Each gun as held, and as a pickup.
SCOPE = ("weapons.Special.Dart_Rifle", "pickups.Weapons.DartRifle_new.Dropped")
BELT_FED = ("weapons.Special.PKM", "pickups.Weapons.PKM_new.Dropped")
BUFFALO = "Animals.Quadrupeds.CapeBuffalo"
RIFLEMAN = "enemy_archetypes.Red_Faction.Assault_Caucasian"


def ahead(state, metres, across=0.0):
    """The point `metres` in front of the player and `across` to the right, at the player's height."""
    x, y, z = state["pos"]
    yaw = math.radians(state["yaw"])
    c, s = math.cos(yaw), math.sin(yaw)
    return x + across * c - metres * s, y + across * s + metres * c, z


def pan(game, degrees, seconds, pitch=None):
    """Turns the view by `degrees` over `seconds`, left positive, at `pitch` or the pitch it has."""
    state = game.state()
    start, pitch = state["yaw"], state["pitch"] if pitch is None else pitch
    began = time.monotonic()
    while (share := min(1.0, (time.monotonic() - began) / seconds)) < 1.0:
        game.look(start + degrees * share, pitch)
        time.sleep(0.02)
    game.look(start + degrees, pitch)


def draw(game, archetype, pickup):
    """Gives a gun and draws it. Inventory Overhaul drops a given gun with no free slot, so there a
    pickup of it is put down within reach and taken."""
    try:
        game.give(archetype)
        return
    except GameError:
        pass
    state = game.state()
    x, y, z = ahead(state, 1.2)
    game.spawn(pickup, x, y, z + 0.3)
    game.look(state["yaw"], -50.0)
    time.sleep(1.5)
    gun = game.pick_up_gun()
    game.look(state["yaw"], state["pitch"])
    if gun != archetype:
        raise GameError(f"{archetype} came to hand neither given nor picked up")
    time.sleep(GUN_DRAW)


def walk_forward(game):
    """Walks ahead until WALK_METRES from where it started. Returns the time.monotonic() the walk had
    covered ALIGN_METRES."""
    x, y, _ = game.state()["pos"]
    aligned = None

    def far_enough():
        nonlocal aligned
        walked = math.dist((x, y), game.state()["pos"][:2])
        if aligned is None and walked >= ALIGN_METRES:
            aligned = time.monotonic()
        return walked >= WALK_METRES

    game.action("move", 1.0, 0.0)
    try:
        walked = eventually(far_enough, WALK_TIMEOUT, interval=0.03)
    finally:
        game.action("move", 0.0, 0.0)
    if not walked:
        raise GameError(f"the player did not cover {WALK_METRES:.0f} m in {WALK_TIMEOUT:.0f} s")
    return aligned


def route(game):
    """Turns right, walks WALK_METRES and turns right again. Returns the time.monotonic() the walk had
    covered ALIGN_METRES, which a session log is lined up by."""
    pan(game, -90.0, TURN_SECONDS)
    aligned = walk_forward(game)
    pan(game, -90.0, TURN_SECONDS)
    return aligned


class Route:
    def __init__(self, game, run=None):
        self.game = game
        self.run = run
        self.phases = []
        self.aligned = None

    @contextmanager
    def phase(self, name):
        entry = {"name": name, "start": time.monotonic()}
        yield
        entry["end"] = time.monotonic()
        self.phases.append(entry)
        if self.run:
            state = self.game.state()
            self.run.shot(self.game, f"{name}: at {state['pos'][0]:.1f}, {state['pos'][1]:.1f}, yaw {state['yaw']:.0f}")

    def play(self):
        game = self.game
        game.option("Invincibility", 1)
        game.option("Infinite ammo", 1)
        game.fix_light(HOUR)
        time.sleep(SETTLE)
        with self.phase("walk"):
            self.aligned = route(game)
        with self.phase("sun"):
            pan(game, 360.0, 10.0, pitch=8.0)
            game.look(game.state()["yaw"], 0.0)
        with self.phase("scope"):
            draw(game, *SCOPE)
            game.action("startironsight", 1.0)
            time.sleep(1.5)
            pan(game, -30.0, 12.0)
            game.action("stopironsight", 1.0)
        with self.phase("fire"):
            draw(game, *BELT_FED)
            game.look(game.state()["yaw"], -4.0)
            for _ in range(3):
                game.fire(1.5)
                time.sleep(1.5)
        with self.phase("flashlight"):
            game.action("toggle_flashlight", 1.0)
            pan(game, 90.0, 10.0, pitch=-5.0)
            game.action("toggle_flashlight", 1.0)
        with self.phase("notebook"):
            game.action("toggle_notebook", 1.0)
            time.sleep(10.0)
            game.action("toggle_notebook", 1.0)
            time.sleep(1.0)
        with self.phase("map"):
            game.action("toggle_gadget", 1.0)
            time.sleep(2.0)
            pan(game, 20.0, 8.0)
            game.action("toggle_gadget", 1.0)
            time.sleep(1.0)
        with self.phase("third person"):
            game.action("toggle_thirdperson", 1.0)
            game.action("move", 1.0, 0.0)
            pan(game, -45.0, 8.0)
            game.action("move", 0.0, 0.0)
            game.action("toggle_thirdperson", 1.0)
            time.sleep(1.0)
        with self.phase("buffalo"):
            state = game.state()
            x, y, z = ahead(state, 25.0)
            game.spawn(BUFFALO, x, y, z + 2.0, state["yaw"] + 180.0)
            time.sleep(12.0)
        with self.phase("fight"):
            state = game.state()
            for across in (-6.0, 0.0, 6.0):
                x, y, z = ahead(state, 40.0, across)
                game.spawn(RIFLEMAN, x, y, z + 2.0, state["yaw"] + 180.0)
            time.sleep(20.0)


def write_phases(route, since):
    """Puts the route's phases beside the session log this launch wrote."""
    logs = [log for log in (install() / "bin").glob("DevTools-session-*.csv") if log.stat().st_ctime >= since]
    if not logs:
        raise GameError("the game wrote no session log")
    log = max(logs, key=lambda log: log.stat().st_ctime)
    phases = [{"name": p["name"], "start": round(p["start"] - route.aligned, 3),
               "end": round(p["end"] - route.aligned, 3)} for p in route.phases]
    log.with_suffix(".phases.json").write_text(json.dumps({"align_metres": ALIGN_METRES, "phases": phases}, indent=1))
    print(log.with_suffix(".phases.json"))


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--check", action="store_true", help="pictures instead of a session log")
    check = parser.parse_args().check

    run = Run("perftest route") if check else None
    since = time.time()
    with launch(SAVE, args=() if check else ["-perftest"]) as game:
        route = Route(game, run)
        began = time.monotonic()
        route.play()
        print(f"route: {time.monotonic() - began:.1f} s")
    for p in route.phases:
        print(f"{p['name']:14}{p['end'] - p['start']:6.1f} s")
    if run:
        print(run.folder / "index.html")
    else:
        write_phases(route, since)


if __name__ == "__main__":
    try:
        main()
    except GameError as error:
        raise SystemExit(f"session failed: {error}")
