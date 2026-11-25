"""Plays a perftest sweep in the session's game copy: for each state in turn, deploys it, plays
session.py under a hard limit and collects its log. The run is started with `perftest.ps1 -Step reset`
first. A state is baseline, a mod, mods joined by +, or without-<mod> for the base less that mod.

    python -I sweep.py baseline aiming-overhaul bus-stop+dialog-system without-UFCP baseline
"""

import subprocess
import sys
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[2] / "scripts"))
from fc2instance import game_processes, session_game  # noqa: E402

# Seconds a session may take, load and quit included, before it and its game are ended.
LIMIT = 480


def perftest(*args):
    subprocess.run(["powershell", "-NoProfile", "-File", str(HERE / "perftest.ps1"), *args], check=True)


def deploy(state):
    if state == "baseline":
        perftest("-Step", "switch", "-State", "baseline")
    elif state.startswith("without-"):
        perftest("-Step", "mod", "-Drop", state[len("without-"):].replace("+", ","))
    else:
        perftest("-Step", "mod", "-Mod", state.replace("+", ","))


def play():
    """One session; False when it failed or ran past LIMIT."""
    session = subprocess.Popen([sys.executable, "-I", str(HERE / "session.py")])
    try:
        return session.wait(LIMIT) == 0
    except subprocess.TimeoutExpired:
        print(f"the session ran past {LIMIT} s: ending it and the game", flush=True)
        session.kill()
        for pid in game_processes(session_game(HERE)):
            subprocess.run(["taskkill", "/f", "/pid", str(pid)], capture_output=True)
        return False


def main():
    states = sys.argv[1:]
    if not states:
        raise SystemExit(__doc__)
    failed = []
    for n, state in enumerate(states, 1):
        print(f"== {n}/{len(states)} {state}", flush=True)
        began = time.monotonic()
        deploy(state)
        if not play():
            failed.append(state)
        perftest("-Step", "collect")
        print(f"{state}: {time.monotonic() - began:.0f} s", flush=True)
    print("failed: " + (", ".join(failed) or "none"))


if __name__ == "__main__":
    main()
