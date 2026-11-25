---
name: perftest
description: Use when asked to measure what a mod costs in performance (frame rate, CPU, GPU, memory, VRAM) - resets the session's game copy to FCSE, UFCP and DevTools, has the user play a session without the mod and one with it, and compares DevTools' session logs
---

# Perftest

Measures one mod's cost. The session's game copy (`C:\Games\fc2instances\<n>`) is reset to FCSE,
UFCP and DevTools; the user plays a session; the mod is added; the user plays the same again; and the
two [Session logs](../../../mods/DevTools/README.md#session-log) are compared.

`perftest.ps1` makes every change to the copy and `compare.py` does the analysis; both sit beside
this file. The user plays the sessions, or `session.py` plays them by script (Scripted sessions,
below). Launch the game yourself only for a scripted one, after the user's OK for the session.

## 0. The game copy

Bind one as `/deploy` step 0 does: `python scripts/fc2instance.py claim --topic "perftest: <mod>"`,
asking the user which copy to take over when it exits 3. A copy without `bin\FCSE.exe` gets FCSE from
`tools\FCSE\build.ps1 -Install "<copy>\bin"`. `perftest.ps1` finds the same copy by the session.

## 1. The mod

- The argument is a folder under `mods/`; ask if it is ambiguous. It needs a `layer/`. A mod without
  one (`legacy-plugin`) cannot be tested this way: say so and stop.
- Read its README for mods it needs, such as Tales of Africa reading in Inventory Overhaul's notebook.
  Those go into both sessions with `-With`, so the difference is the mod alone.
- `git status -- mods/<mod>`: name any uncommitted work, since that is what gets measured.
- The game must be closed.
- If the user says how long a session will be, that is its length in play; otherwise 30 s, the
  length the user plays by design. The comparison scales its blocks to it. A run counts as short only
  below three quarters of its length; one run per side is enough for a small change.

## 2. Build

The script builds nothing, so every layer must be current. For DevTools, UFCP, each `-With` mod and
the mod, run its `build.ps1` with no arguments, plus any layer step its README names
(`build-layer.ps1`, `build_layer.py`). **Never pass `-Install`**: for a layer mod it rebuilds the
patch from that one layer and drops the others (`/deploy` step 2 lists which mods). Sky Overhaul
stages its DLL into the layer only under `-Install`, so copy it yourself as `/deploy` says. Log each
build to a file in the scratchpad and read the tail.

## 3. Reset

```
powershell -File .claude\skills\perftest\perftest.ps1 -Step reset -Mod <mod> [-With <mod>,<mod>] [-Length <seconds>]
```

- Backs up the patch, `bin\plugins` and `fcse.ini` into a new run folder under
  `C:\Games\fc2instances\perftest\<n>\`, outside the copy, so `/instance-clean` keeps the runs.
- Deploys DevTools and UFCP, and any `-With` mods, and removes every other plugin. The backup keeps
  them.
- Sets UFCP's Maximum frame rate to Unlocked, so frame rate and engine CPU show a cost a cap would
  hide. UFCP caps at 60 Hz by default because physics misbehave above it: for a vehicle mod's
  driving, tell the user the handling is not what they play.
- Refuses if the last run was never restored. Ask the user whether to restore it first or pass
  `-Force`.

It prints UFCP's Maximum frame rate and the game's vsync. Vsync is the user's own setting, shared by
every copy: if it is on, ask them to turn it off in the game's options before the session, since while
the game sits at the cap frame time cannot show a cost.

## 4. Session without the mod

Hand over, then stop and wait:
- Launch the game through the copy's `bin\FCSE.exe` with `-perftest`, which turns DevTools' Session log on for
  that launch, and load a save.
- Play the session's length of what the mod touches: drive for a vehicle mod, fight for a combat mod,
  look around for a graphics mod. It has to be repeatable: the same save, route and actions both
  times.
- Set Storm and Rain to Off in the DevTools overlay (Home), on the Environment tab. A storm in one
  session and not the other moves the frame rate more than most mods do.
- Keep the same graphics settings and window size in both sessions. Quit to the desktop at the end.

When the user is done, run `-Step collect`. It moves the log into the run folder and prints its time
in play. If there is no log, or it is marked short, say so and have them play again. If there
is no log, check `DevTools loaded` and `session log: on` in `bin\fcse.log`: without the second, the
game was launched without the switch.

## 5. Session with the mod

Run `-Step mod` and check that the printed plugins include the mod's DLL, if it has one. Then hand
over the same instructions: the same thing as before. Wait, then `-Step collect`.

## Scripted sessions

In place of steps 4 and 5, `python -I session.py` plays one session in the copy with no mouse or keys:
the save from 16 October at 16:00, then a phase for each mod's heaviest work: a walk, a pan across the
sun, the Dart Rifle's scope, PKM bursts, the flashlight, the notebook, the map, the third-person view,
a buffalo and a fight with three soldiers, about 150 s in play. Reset with `-Length 160`. It writes
each phase's time beside the session log, and `compare.py` reads every phase as its own segment. There
is no driving phase: a spawned car cannot be got into by script.

- **Every mod at once** is a sweep: `-Step reset -Mod every-mod -Length 160`, then
  `python -I sweep.py baseline <mod> <mod>+<needed mod> ... without-UFCP baseline` deploys, plays and
  collects each state in turn, and `compare.py <run folder> --summary` writes `summary.md`, a row per
  mod and its frame time phase by phase. The baseline at both ends shows the drift. One state's full
  report is `compare.py <run folder> --state <state>`.

- `--check` plays the route with no session log and a picture after each step: show the user its
  `index.html` before the first measured run of a session.
- One session a side, and the baseline only once per machine and setup: after a change, copy the
  last run's `baseline-*.csv` into the new run folder and play one mod session. Good means accept;
  bad means rework and run once more. The user wants the game launched as few times as possible.
- `perftest.ps1` deploys the builds of the tree it sits in, so from a worktree run the main tree's.
- `python -I switches.py [--mod aiming-overhaul]`, with the mod deployed, splits Sky Overhaul's or
  Aiming Overhaul's cost by part in one session: each switch off for 10 s between 10 s with all on,
  then all off; Aiming Overhaul's down the Dart Rifle's scope. Sky Overhaul's run holds its own
  weather at C4 unless `--weather` names another. Each part is read against the all-on segments
  either side; a saving under 0.1 ms is noise.

## 6. Evaluate

```
python -I .claude\skills\perftest\compare.py "<run folder>"
```

Read its output and look at `report.png`; both are saved in the run folder. For each resource, tell
the user what the mod costs and whether that is more than noise:
- **Frame rate and frame time**, and what bounds the frame: the GPU, the engine thread, or a cap.
- **GPU** time per frame.
- **CPU**:
  - Engine thread CPU per frame is the main thread's work in ms. It compares even when the two frame
    rates differ.
  - Process CPU covers every thread: sound, streaming, physics jobs.
- **Stutter**: the slowest 1% and hitches per minute. Neither has an interval, and small counts are
  noisy.
- **Memory**:
  - Committed and private peaks.
  - The lowest largest free block. The 32-bit process fails an allocation that no block fits, so
    below 256 MB is a warning and below 128 MB a danger.
  - The VRAM peak.

  Peaks follow where the session went, so a few tens of MB either way is not the mod.

Read the segment the mod works in, such as "in a vehicle" for a vehicle mod. "All play" mixes on foot
and driving, so its interval is wider. Pass on every warning the script printed: uneven time in a
segment, different settings, an unexpected plugin difference. Give each change in ms per frame and in
percent.

If a change that matters comes out as noise with a wide interval, offer another round:
1. `-Step switch -State baseline`, a session, `-Step collect`.
2. `-Step switch -State mod`, a session, `-Step collect`.
3. Compare again. It reads every `baseline-*.csv` and `mod-*.csv` in the folder.

## 7. Put the copy back

Ask whether to restore the setup from before the reset. `-Step restore` puts back the patch and every
plugin. A run folder holds three copies of the patch, about 150 MB each:
say so, and leave deleting old ones to the user.
