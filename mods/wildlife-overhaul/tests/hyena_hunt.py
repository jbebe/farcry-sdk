import math
import sys
import time
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "tools" / "fc2drive"))
from fc2drive import Run

# Three hyenas 50 m north of a player who stands still on the range, watched for a minute.
SPOT = (256.0, 110.0, 16.5)
OFFSETS = (-6.0, 0.0, 6.0)
WATCH = 60.0
BITE = 3.0


def xyz(pos):
    return (pos["x"], pos["y"], pos["z"]) if isinstance(pos, dict) else tuple(pos)


def flat(a, b):
    return math.hypot(a[0] - b[0], a[1] - b[1])


run = Run("hyena hunt", mods=["wildlife-overhaul"])
with run.launch("demorange") as game:
    game.fix_light(hour=12)
    game.goto(*SPOT, yaw=0.0)
    time.sleep(1.0)
    me = xyz(game.entity("player")["pos"])
    hyenas = [game.spawn("Animals.DLC.Hyena", me[0] + dx, me[1] + 50.0, me[2] + 0.3, 180.0) for dx in OFFSETS]
    names = [game.entity(h)["name"] for h in hyenas]
    run.expect("every hyena spawned", all(n == "Animals.DLC.Hyena" for n in names), str(names))

    start_health = game.entity("player")["health"]
    closest = [math.inf] * len(hyenas)
    crowded = 0
    first_bite = None
    shots = {5.0: "trotting in", 15.0: "closing"}
    begun = time.monotonic()
    while (t := time.monotonic() - begun) < WATCH:
        me = xyz(game.entity("player")["pos"])
        health = game.entity("player")["health"]
        distances = [flat(xyz(game.entity(h)["pos"]), me) for h in hyenas]
        closest = [min(c, d) for c, d in zip(closest, distances)]
        crowded = max(crowded, sum(d < BITE + 1.0 for d in distances))
        run.note(f"{t:5.1f} s  health {health:.0f}  distances " + " ".join(f"{d:5.1f}" for d in distances))
        if first_bite is None and health < start_health:
            first_bite = t
            run.shot(game, "first bite")
        for at, label in list(shots.items()):
            if t >= at:
                run.shot(game, label)
                del shots[at]
        if health < start_health * 0.4:
            break
        time.sleep(0.5)
    run.shot(game, "end")

    run.expect("every hyena came within 20 m", all(c < 20.0 for c in closest), str([round(c, 1) for c in closest]))
    run.expect(f"a hyena came within {BITE} m", min(closest) < BITE, f"{min(closest):.1f} m")
    run.expect("a bite took health", first_bite is not None, f"{start_health:.0f} -> {health:.0f}")
    run.expect("one hyena at a time at the player", crowded <= 1, f"{crowded} within {BITE + 1.0} m at once")
run.finish()
