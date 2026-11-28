# UFCP — Unofficial Far Cry Patch

Bugs Ubisoft never patched, almost all fixed in the running game instead of in the files on disk.
The two data changes, the weapon switch's and Infamous healing's, merge with the data mods you
already have, and nothing is left behind when you remove them.

Requires FCSE (the Far Cry Script Extender) 1.5.0 or later, the plugin loader, released from the
same place as this archive — and Far Cry 2 v1.03, either the Steam/Ubisoft Connect build or the
GOG/retail one. DevTools, a separate plugin from the same project, is for working on the game rather
than playing it: it holds the developer console, booting straight into a save with `-load`, and
skipping the intro movies and title screen.

## Installing

This archive is a JackAll layer: `plugins\` is the FCSE plugin, and `mods\` holds the weapon
switch's state machine change. Install FCSE first: `FCSE.exe` goes next to the game's own
`FarCry2.exe`, in `bin\`.

- **Vortex**: with the Far Cry 2 extension 0.8.0 or later installed, drop the zip in and enable it.
- **JackAll** 1.9.0 or later: add the zip in the app, or from the command line:

```
jackall-cli mod build   --game "C:\Games\Far Cry 2" --layer ufcp.zip
jackall-cli mod restore --game "C:\Games\Far Cry 2"
```

`mod restore` is the uninstall, and removes the plugin too. Launch `FCSE.exe` instead of
`FarCry2.exe`; `bin\fcse.log` lists what was applied.

## Fixes

Always applied. A fix that needs a switch is a preference in disguise.

- **Jackal tapes** — the same recording, usually *#09. Stealing Boots*, plays every time in the
  southern map instead of advancing through the set.
- **Predecessor tapes** — restores the seven Intel Bonus predecessor missions.
- **Machetes** — restores the Primitive and Homemade machete variants. Pick one in the game's own
  Options → Game → Machete Type.
- **Exit crash** — quitting through Exit Game faulted instead of closing cleanly.
- **Mouse speed cap** — a fast flick turned the view less far than a slow one, because the gamepad's
  output ceiling was applied to the mouse as well.
- **Menu cursor** — a slow mouse movement did not move the menu cursor at all, as if behind a
  deadzone.
- **Weapon switch after a shot** — after a shot from the M1903, the Ithaca, the Dart Rifle or the
  silenced shotgun, no other weapon could be drawn until the bolt or pump had been worked.
- **Critical healing on Infamous** — the critical healing animations never played on Infamous: the
  game named a setting for it that does not exist. On the last bar you now bleed out as on the
  other difficulties.
- **Monocular** — with a mouse, the zoomed view turned as fast as the unzoomed one, so the smallest
  movement jumped across the picture. It now turns the way a scope does at its zoom.
- **High-precision timer** — loading screens ran far below the 30 FPS they are paced for.
- **Grass under spot lights** — headlights and flashlights left grass black however close it was.
- **Many cores** — on a PC with 32 or more logical processors the game closed at the splash screen,
  because its hardware detection counted processors in a loop that never ended there.
- **CPU and GPU utilisation** — idle workers spun in the queue's critical section, the GPU could
  never run a frame ahead, and with a frame cap set the limiter burned a whole core busy-waiting for
  its deadline.
- **Hybrid cores** — on a CPU with performance and efficiency cores, such as Intel's since Alder
  Lake, the game runs on the performance cores alone, chosen by itself, so nothing the frame waits
  for lands on a slower core. Where they have fewer than 8 threads, and on any other CPU, it keeps
  every processor.

The two restorations unlock content that ships inside the game's own files but is held behind an
ownership check that can no longer succeed: both were Ubisoft promotions that ended, and the service
and registry key they depended on are gone. Nothing anyone can still buy is bypassed.

## Options

In the Mod Configuration Menu, on the Options screen, saved in `bin\fcse.ini`. All but one leave
the game exactly as it shipped until you change them — the frame rate is capped at 60 out of the
box, one row away from the stock behaviour.

- **Field of view** — 65 to 140 degrees, default 75, the game's own. The view on foot, cutscenes
  and ladders included; the sights, scopes and vehicles keep their own, and an arms dealer's
  computer is seen at the game's own view.
- **Weapon field of view** — the weapon and arms. Same as field of view by default, as the game
  ties them, or 45 to 140 degrees of their own.
- **Maximum frame rate** — the engine's own limiter, capped at 60 by default. Takes effect without
  a restart.
- **Display mode** — borderless, applied on the next launch.

## Credits

Much of the input, field-of-view, frame-rate and utilisation work is ported from **FC2JackalFix**
(https://github.com/TGP482/FC2JackalFix) by Joshhhuaaa and TGP482, whose field-of-view work in turn
credits **FoxAhead's Far Cry 2 Multi Fixer**. That code is covered by FC2JackalFix's licence:

```
MIT License

Copyright (c) 2026 Joshhhuaaa, TGP482

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```
