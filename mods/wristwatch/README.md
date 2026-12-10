# Wristwatch

Unfinished. A watch worn on the left wrist that shows the game's time, raised on its own key, and
able to fast-forward time. The features and what is still to be tried in game are in
[STATUS.md](STATUS.md); the design log is `docs/docs/design/wristwatch.md`.

- The game's own watch at half size on Reuben's leather strap, worn on the inside of the left wrist of every
  character, seated per character, its hands turned from the game's clock.
- The **Watch** control (6 by default, rebindable in Options > Controls) raises the wrist and puts
  the held item away, a gun or a gadget such as the map; pressed again it lowers it. A weapon's or the
  map's key puts the watch away for that item, with the dial open too: the watch's idle joins the
  states `AllowWeaponSwitch` switches from, and the inventory is locked during the raise only until
  the watch is up, and where it was locked already. Esc opens the pause menu; at a bed it ends the
  dial, as in the stock game. It cannot be raised in a vehicle, on a ladder, a mounted gun or the hang
  glider, or while swimming.
- The eight stock watch banks remade on the left arm only: it brings the worn watch to where the stock
  watch is held, palm to the eye, and the right hand's turning stays the game's own. The bed raises
  the same view.
- Fast-forward from the dial away from a bed, once a safe house is unlocked and no merc is alerted:
  the stock sleep's curve, no heal and no save. While the clock runs fast, at a bed too, the AI
  ignores the player and nothing hurts them.

Everything that can be data is data in `layer\`; the FCSE plugin in `src\` does only what data cannot
reach.

## Compatibility

Scubrah's Patch's watch-on-a-key feature replaces the same plain-raise bank and binds 6 to its own
watch control; install one or the other.

## Settings

On the plugin's page in the Mod Configuration Menu, stored under `[Wristwatch]` in `bin\fcse.ini`:

| Setting | Values | Default |
|---|---|---|
| Fast-forward from the watch | Yes / No | Yes |

## Layout

```
src\                         the FCSE plugin
  fit.h                      the watch's mount and arm seats, written by the model build
  watch.cpp                  the Watch press, spent once a frame
  worn.cpp                   the watch entity on the left forearm, its hands set from the game's clock
  raise.cpp                  raising and lowering the stock Watch gadget through the inventory
  skip.cpp                   the dial's confirm: runs the day's clock fast to the dialled time
  protect.cpp                the player ignored and unhurt while the clock runs fast
  engine\                    the game's own seams: the frame, the signal dispatcher, the local player and
                             its pawn, entities and skeletons, spawning, the clock and its scale,
                             world unload, safehouses, the AI's alerts, the game profile, Lua, sound
layer\mods\
  config\                    the toggle_watch control and its binding on foot and in the dial's map, and
                             Esc in the dial's map opening the pause menu
  scripts\                   the watch's idle among the states a weapon's or the map's key switches from
  languages\                 the control's label, in every language
layer\plugins\wristwatch\    the built plugin, staged here by build.ps1
```

## Building

```
.\build.ps1                                  # x86 release -> layer\plugins\wristwatch\Wristwatch.dll
.\build.ps1 -Install "C:\Games\Far Cry 2\bin"   # and build the layer into the game
```
