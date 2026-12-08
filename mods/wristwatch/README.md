# Wristwatch

Unfinished. A watch worn on the left wrist that shows the game's time, raised on its own key, and
able to fast-forward time. Only the key, the plugin's skeleton and its setting exist so far; the
features are listed in [STATUS.md](STATUS.md).

Planned: the stock watch at half size on Reuben's leather strap, sunk into the left wrist; hands
that show the game's time; the new **Watch** control (6 by default, rebindable in Options >
Controls) raising the wrist and putting the held item away, nothing at the wheel; left-arm clips in
the elbow-out pose; the bed raising the same view; fast-forward outdoors from the dial, and the AI
ignoring the player while the clock runs fast. Everything that can be data is data in `layer\`; the
FCSE plugin in `src\` does only what data cannot reach.

## Settings

On the plugin's page in the Mod Configuration Menu, stored under `[Wristwatch]` in `bin\fcse.ini`:

| Setting | Values | Default |
|---|---|---|
| Fast-forward from the watch | Yes / No | Yes |

## Layout

```
src\                         the FCSE plugin
  watch.cpp                  the Watch press, spent once a frame
  worn.cpp                   the watch entity on the left forearm, its hands set from the game's clock
  raise.cpp                  raising and lowering the stock Watch gadget through the inventory
  skip.cpp                   the dial's confirm: runs the day's clock fast to the dialled time
  protect.cpp                the player ignored and unhurt while the clock runs fast
  engine\                    the game's own seams: the frame, the signal dispatcher, the local player and
                             its pawn, entities and skeletons, spawning, posing, the clock and its scale,
                             world unload, safehouses, the AI's alerts, the game profile, Lua, sound
layer\mods\
  config\                    the toggle_watch control and its binding on foot and in the dial's map
  languages\                 the control's label, in every language
layer\plugins\wristwatch\    the built plugin, staged here by build.ps1
```

## Building

```
.\build.ps1                                  # x86 release -> layer\plugins\wristwatch\Wristwatch.dll
.\build.ps1 -Install "C:\Games\Far Cry 2\bin"   # and build the layer into the game
```
