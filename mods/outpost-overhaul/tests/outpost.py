"""What the tests of Outpost Overhaul share: the test range's guard post, the plugin's lines on the combat
log, and the steps that bring the post to the state a test is about. Importing it starts a watchdog that
ends the game and the test after 7.5 minutes, so a hung game never outlives its run.
"""

import math
import os
import re
import subprocess
import sys
import threading
import time
from pathlib import Path

FC2DRIVE = Path(__file__).resolve().parents[3] / "tools" / "fc2drive"
sys.path.insert(0, str(FC2DRIVE))
sys.path.insert(0, str(FC2DRIVE / "scenarios"))
import fc2drive
from fc2drive import GameError, Run, eventually
from perception import Log

WATCHDOG = 450.0
MARKER = 2099100000000000500
GUARDS = [MARKER + n for n in range(1, 5)]
POST = (416.0, 160.0)
# The two ghost patrols on the range's road loop, and the loop's path.
JEEP = MARKER + 11
ROVER = MARKER + 12
LOOP = MARKER + 10
# The player's start of the Range tab's guard post, 20 m south of it; a spot 65 m south, outside the
# 50 m the plugin counts as near; and the far side of the range, where the post's sector is unloaded.
NEAR = (416.0, 140.0, 16.5)
OUTSIDE = (416.0, 95.0, 16.5)
FAR = (60.0, 450.0, 16.5)
ENEMY = "enemy_archetypes.Blue_Faction.Assault_Caucasian"
GROUND = 16.0625
GUN = "weapons.Primary.AK47"
# Corrections of an aim at most, and the error in degrees that is aimed enough.
AIM_STEPS = 4
AIM_ERROR = 0.7
# The health at or under which a soldier is down, and the aim's height above his feet then.
DOWNED = 49.0
DOWN_AIM = 0.3

SPAWNED = re.compile(r"outpost (\d+) guard (\d+) spawned (friendly|hostile)")
LEFT = re.compile(r"outpost (\d+) guard (\d+) left the world")
ON_FOOT = re.compile(r"patrol (\d+) on foot, (\d+) men")
MEMBER = re.compile(r"patrol (\d+) member (\d+)")
WALKERS_GONE = re.compile(r"patrol (\d+) walkers gone")
CIVILIANS = re.compile(r"patrol (\d+) civilians, (\d) in (\S+)")
RIDER = re.compile(r"patrol (\d+) civilian (\d+)")
HORN = re.compile(r"patrol (\d+) (honks|horn refused)")
TAKEN = re.compile(rf"outpost {MARKER} taken")
# In any post's `taken` line: the posts on the player's side in both worlds, and this world's markers seen.
HELD = re.compile(r"taken, (\d+) on the player's side, (\d+) of (\d+) markers seen")
BETRAYED = re.compile(rf"outpost {MARKER} betrayed")
REVERTED = re.compile(rf"outpost {MARKER} reverted")
PLAYER_HIT = re.compile(r"player hit:")
SOLDIER_HIT = re.compile(r"soldier \w+ hit:")
DIED = re.compile(r"soldier \w+ died, not by the player")
# Seconds for a guard to spawn after the player arrives.
SPAWNS = 40.0
# Seconds for a spawned garrison to stand.
SETTLE = 2.0
# Seconds for the post's sector to unload once the player is gone.
UNLOADS = 45.0
# Seconds for the plugin to take a post once the player steps inside, and for a post to show it stays untaken:
# the plugin wants the player near for three of its one-second polls.
TAKES = 10.0
UNTAKEN = 6.0
# Seconds for the message of a post taken to be up.
MESSAGE = 1.5
# Tries at a garrison with `need` guards alive after their spawn.
TRIES = 4
# Seconds for a range ghost to come out after its 120 s in, and for a patrol's riders to be grouped.
COMES_OUT = 175.0
GROUPED = 20.0
# A soldier is a guard when he stands within this many metres of the post's marker.
GUARD_RADIUS = 14.0


def _watchdog():
    for pid in fc2drive.game_processes(fc2drive.install()):
        subprocess.run(["taskkill", "/f", "/pid", str(pid)], capture_output=True)
    print("watchdog: the test ran past its limit, the game was ended")
    os._exit(5)


_timer = threading.Timer(WATCHDOG, _watchdog)
_timer.daemon = True
_timer.start()


class Events:
    """Every line of the launch's combat log, read as it grows."""

    def __init__(self):
        self._log = Log()
        self.lines = []

    def poll(self):
        self.lines += self._log.new_lines()
        return self.lines

    def mark(self):
        return len(self.poll())

    def since(self, mark, pattern):
        return [line for line in self.poll()[mark:] if pattern.search(line)]

    def wait(self, pattern, seconds, mark=0, count=1):
        """The lines matching since `mark` once there are `count` of them, or None after `seconds`."""
        return eventually(lambda: (found := self.since(mark, pattern)) and len(found) >= count and found,
                          seconds, interval=0.25)


def alive(game):
    """Each guard's health, None for one the world holds no entity for."""
    health = []
    for guard in GUARDS:
        try:
            health.append(game.entity(guard)["health"])
        except GameError:
            health.append(None)
    return health


def crew_in_sight(game):
    """The soldiers sight() reports farther than GUARD_RADIUS from the post: a road patrol's crew."""
    return [s for s in game.sight() if math.hypot(s["pos"][0] - POST[0], s["pos"][1] - POST[1]) > GUARD_RADIUS]


def remove(game, *entities):
    """Takes entities out of the world as they are, a living soldier alive."""
    game.lua(" ".join(f"RemoveEntity('{entity}')" for entity in entities))


def remove_patrols(game):
    """Takes the range's two ghost patrols out of the world, so no crew comes round to fight at the post; they
    stay gone until the world is loaded again."""
    remove(game, JEEP, ROVER)


def kill(game, entity):
    """A crush stim of a kind that kills outright, which the combat log reports as a death not by the player."""
    game.lua(f"SendPierceStimNoOrigin('{entity}', 1000)")


def kill_guards(game):
    for guard, health in zip(GUARDS, alive(game)):
        if health is not None and health > 0:
            kill(game, guard)


def god_state():
    """Whether DevTools last logged its god mode on; it logs only when it changes, and starts off."""
    log = fc2drive.install() / "bin" / "fcse.log"
    lines = [line for line in log.read_text(encoding="utf-8", errors="replace").splitlines()
             if "invincibility: o" in line]
    return bool(lines) and lines[-1].rstrip().endswith("invincibility: on")


def set_god(game, on):
    """Sets Invincibility and waits until fcse.log says it took; the state read back is returned."""
    game.option("Invincibility", 1 if on else 0)
    eventually(lambda: god_state() == on, 5.0, interval=0.25)
    return god_state()


def go(game, spot, yaw=0.0):
    game.goto(spot[0], spot[1], spot[2], yaw)


def go_far(game, run=None):
    """Takes the player to the far side of the range and waits for the guards' entities to unload."""
    go(game, FAR)
    gone = eventually(lambda: all(h is None for h in alive(game)), UNLOADS, interval=1.0)
    if run is not None:
        run.expect("the post's sector unloads with the player far away", bool(gone), f"guards: {alive(game)}")
    return bool(gone)


def stage(game, events, run, spot, need, tries=TRIES):
    """Unloads the post's sector and brings the player back to `spot`, until `need` guards are alive
    after their spawn, at most TRIES times. Nobody is meant to take damage while it waits, so god mode is on.
    Answers the log mark from before the last try's spawns and the guards' health then."""
    set_god(game, True)
    for attempt in range(1, tries + 1):
        go_far(game)
        mark = events.mark()
        go(game, spot)
        got = events.wait(SPAWNED, SPAWNS, mark, 4)
        time.sleep(SETTLE)
        health = alive(game)
        run.note(f"try {attempt}: {len(got or [])} guard spawns, health {health}")
        if sum(h is not None and h > 0 for h in health) >= need:
            break
    return mark, health


def take_post(game, events, run):
    """Clears the post: the garrison is spawned hostile with the player 65 m off, killed by stim, and the
    player steps to 20 m. Answers once the post is reported taken, with the log's mark after it."""
    mark, _ = stage(game, events, run, OUTSIDE, 0)
    kill_guards(game)
    time.sleep(2.0)
    go(game, NEAR)
    taken = events.wait(TAKEN, 10.0, mark)
    run.expect("the cleared post is taken", bool(taken), lines_text(taken or []))
    return events.mark()


def civilians_only(game):
    """Has every land patrol that comes out from now on come out as civilians."""
    game.setting("OutpostOverhaul", "FootShare", 0)
    game.setting("OutpostOverhaul", "CivilianShare", 100)


def civilians_out(game, events, run):
    """Every patrol to civilians, the range's post unloaded and the player back 20 m from it, until a patrol comes
    out as civilians and its riders are grouped. Answers the log mark from before and the riders' ids."""
    civilians_only(game)
    go_far(game, run)
    mark = events.mark()
    go(game, NEAR)
    out = events.wait(CIVILIANS, COMES_OUT, mark)
    run.expect("a patrol comes out as civilians", bool(out), lines_text(events.since(mark, CIVILIANS)))
    events.wait(RIDER, GROUPED, mark, 2)
    time.sleep(SETTLE)
    return mark, sorted({RIDER.search(line).group(2) for line in events.since(mark, RIDER)})


def riders_state(game, riders):
    """Each rider's health (None for a car) and position, None for one the world does not hold."""
    found = {}
    for rider in riders:
        try:
            state = game.entity(rider)
            found[rider] = (state.get("health"), state["pos"])
        except GameError:
            found[rider] = None
    return found


def untaken(events, mark):
    """Waits UNTAKEN seconds and answers the lines since `mark` that report the post taken; none is the pass."""
    time.sleep(UNTAKEN)
    return events.since(mark, TAKEN)


def quickload(game, seconds=15.0, save=True):
    """Quicksaves unless `save` is off, quickloads and waits until the game is ready again; answers whether the
    load began within `seconds`."""
    if save:
        game.quicksave()
    game.action("quickload", 1.0)
    started = eventually(lambda: not game.state()["ready"], seconds)
    game.wait_ready()
    return bool(started)


def armed_at_friendly_post(game, events, run):
    """Gives the player an unlimited gun, takes the post with no road patrols about, and brings the player back
    to its four friendly guards. Answers `stage`'s log mark and the guards' health."""
    game.option("Infinite ammo", 1)
    game.give(GUN)
    remove_patrols(game)
    take_post(game, events, run)
    return stage(game, events, run, NEAR, 4)


def betray(game, events, burst=0.4, seconds=90.0):
    """Shoots the first living guard in bursts of `burst` s until he drops, the post is reported betrayed or
    `seconds` pass. Answers the log mark from before the first burst, his health after each burst and his health
    before the first."""
    target = first_living(game)
    mark = events.mark()
    shots = []
    if target is None:
        return mark, shots, None
    guard, start = target
    deadline = time.monotonic() + seconds
    while target is not None and target[0] == guard and time.monotonic() < deadline \
            and not events.since(mark, BETRAYED):
        shots.append(shoot(game, guard, burst))
        target = first_living(game)
    return mark, shots, start


def aim_at(game, entity, up=1.2):
    """Points the view at an entity's body from where the camera is."""
    state = game.state()
    target = game.entity(entity)["pos"]
    camera = state["camera"]["pos"]
    dx, dy = target[0] - camera[0], target[1] - camera[1]
    flat = math.hypot(dx, dy)
    yaw = math.degrees(math.atan2(-dx, dy))
    pitch = math.degrees(math.atan2(target[2] + up - camera[2], flat))
    # The camera carries the gun's recoil, which a look does not clear: what the camera shows after the
    # look is the error to take out with a second one.
    set_yaw, set_pitch = yaw, pitch
    for _ in range(AIM_STEPS):
        game.look(set_yaw, set_pitch)
        time.sleep(0.25)
        shown = game.state()["camera"]
        off_yaw, off_pitch = yaw - shown["yaw"], pitch - shown["pitch"]
        if abs(off_yaw) < AIM_ERROR and abs(off_pitch) < AIM_ERROR:
            break
        set_yaw, set_pitch = set_yaw + off_yaw, set_pitch + off_pitch
    return flat


def lines_text(lines, limit=6):
    return " | ".join(line[:160] for line in lines[:limit])


def foot_rule_violations(lines):
    """The `on foot` lines that came for a ghost whose walkers were still out: no `walkers gone` line for it since
    its last `on foot` line."""
    out = set()
    violations = []
    for line in lines:
        out_line = ON_FOOT.search(line)
        gone_line = WALKERS_GONE.search(line)
        if out_line:
            if out_line.group(1) in out:
                violations.append(line)
            out.add(out_line.group(1))
        elif gone_line:
            out.discard(gone_line.group(1))
    return violations


def first_living(game):
    """The first guard with health left and that health, or None."""
    health = alive(game)
    return next(((guard, h) for guard, h in zip(GUARDS, health) if h is not None and h > 0), None)


def shoot(game, guard, seconds):
    """Aims at the guard, low once he is down, and fires for `seconds`; answers his health after."""
    aim_at(game, guard, up=DOWN_AIM if game.entity(guard)["health"] <= DOWNED else 1.2)
    game.fire(seconds)
    return game.entity(guard)["health"]


def blue_at_guards(game, events, seconds, tries=3):
    """A Blue soldier let at the guards for `seconds` and then killed; answers the guards' health before and
    after, his own, and the combat log's deaths, or None when no spawn of his escaped the fall-to-death stim."""
    for _ in range(tries):
        before = alive(game)
        mark = events.mark()
        enemy = game.spawn(ENEMY, POST[0], POST[1] + 28.0, GROUND + 0.5, 180.0)
        blue = f"{int(enemy) & 0xFFFFFFFF:08X}"
        time.sleep(seconds)
        deaths = [line for line in events.since(mark, DIED) if blue in line]
        if any("stim type 4 level 1000" in line for line in deaths):
            continue
        result = {"guards": f"{before} -> {alive(game)}", "blue": game.entity(enemy)["health"],
                  "blue's death": lines_text(deaths), "deaths": lines_text(events.since(mark, DIED), 4)}
        kill(game, enemy)
        return result
    return None
