"""The gun kept low after a sprint: the sprint's end holds it as long as the gun takes to come up, and
after that it stays low until fire or aim is pressed, which fire or aim at once as the gun comes up;
a gun switched to comes up at once.
"""

import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "tools" / "fc2drive"))
from fc2drive import Run, eventually

# Open ground on the range.
LANE = (256.0, 110.0, 16.5)
RIFLE = "weapons.Primary.AK47"
# Seconds sprinted, and waited after it with nothing pressed; an AK-47 comes up in 0.38 s.
SPRINT = 1.5
WAIT = 2.0
RISE = 0.38
# Seconds within which a press acts at once, allowing for the pipe's lag.
AT_ONCE = 0.2


def sprint(game, wait=WAIT):
    """A sprint forward, the key sent as held, then a stop."""
    game.action("move", 1.0, 0.0)
    end = time.monotonic() + SPRINT
    while time.monotonic() < end:
        game.action("lock_sprint", 1.0)
        time.sleep(0.1)
    game.action("unlock_sprint", 0.0)
    game.action("move", 0.0, 0.0)
    time.sleep(wait)


def magazine(game):
    return game.state()["magazine"]


def fov(game):
    return game.state()["camera"]["fov"]


def first_shot(game, before, seconds):
    """Seconds from now until the magazine drops below `before`, or None."""
    start = time.monotonic()
    fired = eventually(lambda: magazine(game) < before, seconds, interval=0.02)
    return time.monotonic() - start if fired else None


run = Run("gun low after sprint", mods=["aiming-overhaul"])
with run.launch("demorange") as game:
    game.option("Invincibility", 1)
    game.setting("AimingOverhaul", "Sway", False)
    game.goto(*LANE, yaw=0.0)
    game.look(0.0, -5.0)
    secondary = next(g["archetype"] for g in game.guns() if ".Secondary." in g["archetype"])
    game.give(secondary)
    game.give(RIFLE)
    time.sleep(1.0)
    run.shot(game, "up before the sprint")

    # Low after the sprint, and a tap fires at once as the gun comes up.
    sprint(game)
    run.shot(game, f"low {WAIT:.0f} s after the sprint")
    before = magazine(game)
    game.action("startshooting", 1.0)
    time.sleep(0.05)
    game.action("stopshooting", 0.0)
    run.shot(game, "coming up from the tap")
    time.sleep(0.1)
    run.expect("a tap while low fires at once", magazine(game) < before, f"{before} -> {magazine(game)}")
    time.sleep(1.0)
    run.shot(game, "up after the tap")

    # Fire held from low: the first round leaves at once.
    sprint(game)
    before = magazine(game)
    game.action("startshooting", 1.0)
    delay = first_shot(game, before, 2.0)
    game.action("stopshooting", 0.0)
    run.expect_between("fire held from low: the first round at once, seconds", delay, 0.0, AT_ONCE)

    # Fire held right as the sprint ends: the first round waits for the gun to come up.
    sprint(game, wait=0.0)
    before = magazine(game)
    game.action("startshooting", 1.0)
    delay = first_shot(game, before, 2.0)
    game.action("stopshooting", 0.0)
    run.expect_between("fire held as the sprint ends: the first round after the rise, seconds", delay,
                       RISE - 0.15, RISE + 0.4)
    time.sleep(1.0)

    # Aim from low: the sights start coming at once.
    sprint(game)
    hip = fov(game)
    game.action("startironsight", 1.0)
    start = time.monotonic()
    zooming = eventually(lambda: fov(game) < hip - 1.0, 2.0, interval=0.02)
    began = time.monotonic() - start if zooming else None
    time.sleep(1.2)
    run.shot(game, "aimed from low")
    aimed = fov(game)
    game.action("stopironsight", 0.0)
    run.expect_between("aim from low: the zoom begins at once, seconds", began, 0.0, AT_ONCE)
    run.expect("aim from low: the sights up", aimed < hip - 3.0, f"{hip:.1f} -> {aimed:.1f}")
    time.sleep(1.0)

    # A gun switched to while low comes up.
    sprint(game)
    game.action("select_secondary_weapon", 1.0)
    game.action("select_secondary_weapon", 0.0)
    switched = eventually(lambda: game.state()["gun"] == secondary, 5.0)
    time.sleep(1.5)
    run.shot(game, "switched to while low")
    before = magazine(game)
    game.action("startshooting", 1.0)
    time.sleep(0.15)
    game.action("stopshooting", 0.0)
    time.sleep(0.2)
    run.expect("the switched-to gun came to hand", bool(switched))
    run.expect("the switched-to gun fires at once", magazine(game) < before, f"{before} -> {magazine(game)}")
run.finish()
