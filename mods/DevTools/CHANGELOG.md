# Changelog

Notable changes to DevTools, loosely following
[Keep a Changelog](https://keepachangelog.com/en/1.0.0/).

## [Unreleased]

### Added
- **Bullet impacts**: an option, off by default, and a checkbox on the Armory tab, that draw a dot
  in the world at every bullet hit for four seconds, red for the player's and blue for anyone
  else's, drawn over the frame in exact colours and hidden behind walls; the remote command `impacts`
  lists them.
- **Buy all accessories**: a button on the Armory tab, and the remote command `buyaccessories`, that
  mark Weapon Customization's seven arms-dealer accessories bought in the current save without
  diamonds, so every gun offers all it takes. They stay bought in that save.
- **A guard post on the test range**: an ammo marker with four placed soldiers and their guard
  points at (416, 160), and a Range tab button that puts you in front of it. The soldiers stand on
  buried barriers, so they live through spawning far from the player.
- **A road-patrol loop on the test range**: an 889 m route east of the hub that passes 30 m from the
  guard post, with a Wrangler patrol and a Rover patrol with an M249 on it, starting on opposite
  sides, as retail places its patrols.
- **Weather tab** for Sky Overhaul's weather: a button for each weather to hold it in place of the
  timeline, a storm cell put overhead or upwind, and the weather overhead, what it is turning into,
  its rain, wind and fog, and how near its storm cells are. A page added in a later version shows
  as it would on a new install, even with pins saved before it.
- **More guns in the Armory**: the DLC's silenced shotgun, sawed-off shotgun and crossbow, and the gold
  AK-47.
- **Start a malaria attack** at once, minor or major, from the Player tab. Bring the next malaria
  attack says what its argument is and when the game ignores it.
- **A tree garden on the test range**: one of each main tree species in a row west of the hub, for
  looking at how trees sway and are shaped.
- **Session log**, off unless launched with `-perftest`: every frame of a session, its
  time, GPU time, whether the player is in play and in a vehicle, and a once-a-second CPU, memory and
  VRAM sample, written to a CSV in `bin\`, to compare a session with a mod against one without.
- **Combat log**, off unless launched with `-combatlog`: every hit on the player and by him, and
  every line other mods send on FCSE's `combat` channel, Combat Overhaul's shots among them, in
  one timeline in `bin\devtools-logs`, with `fight_report.py` to report a session's fights.
- **Remote control**, off unless launched with `-devtoolsremote`: a local pipe, named after the install's
  folder so games from different installs each serve their own, for a program to read the
  game's state, teleport, fire actions, take screenshots and make and play recordings. For automated
  tests it also points the view, reads the camera, stance and any entity's position, health and
  components, spawns and clears entities, reports what soldiers see of the player, sets any mod's
  setting for one launch, stops the game clock, and sends a line to any plugin listening on an FCSE
  channel. Its state says whether the gun in hand is jammed. `buy <item>` marks one of the arms
  dealer's items bought as a purchase records it, without spending diamonds.
- **Skip intro** and **skip title screen** fixes, moved from UFCP and always applied: the logo and
  rating movies and the "press any key" screen no longer stand between a launch and the menu. Ported
  from FC2JackalFix (MIT, Joshhhuaaa and TGP482).
- **Fast loading** option, on by default. A save load stops waiting for things a single-player
  reload never needs:
  - the request thread's sleep between passes, on four or more processors
  - a 10-a-frame shader budget, raised to 1,000
  - the renderer's second camera pass
  - the session delete's one-second linger
  - Continue's 1.5 s pause
  - polling an unplugged gamepad on every frame
- First release. DevTools is the developer half of what UFCP was carrying, split into a plugin of
  its own: UFCP is what a player installs, this is what a modder or a reverse engineer installs.
- **Savegame launch** fix. `-load <name>.sav` quit to desktop instead of booting straight into the
  save, which is the fastest way to iterate on one.
- **Developer console** option, off by default. Far Cry 2's own console opens on `~`, but roughly 57
  of its commands are marked developer-only and answer "Unknown command" — `load_level`,
  `set_health`, `teleport_to_current_objective`, `aidebugtool`, `console_dump_elements` among them.
  Turning this on lists and runs them. The separate filter that keeps multiplayer-only and
  editor-only commands out of a single-player console is left alone.
- **Invincibility** option, off by default. God mode that holds: the profile flag re-applied every
  frame, a health floor that lifts an already-hurt player back above the failure threshold through
  the engine's own `SetToMax`, and vehicle protection on both damage entry points. The three states
  that park the player below the threshold on purpose - forced failure, buddy rescue, revive
  invulnerability - are left alone, so a rescue still plays out. Drowning stays lethal.
- **Infinite ammo** option, off by default, and the syringe fix that has to come with it. The
  engine's shared item decrementer returns early while the unlimited-ammo flag is set, which made
  healing free as well; the three syringe call sites are told apart by return address and the flag
  is cleared around that one call. This corrects the `cheat_UnlimitedAmmo` catalog row too.
- **Unlock all weapons** option, off by default. The profile flag bypasses the per-weapon unlock
  list only; the two act-tag comparisons in `CWeaponBazaar::IsWeaponUnlocked` are what hold the rest
  of the bazaar back, and both are patched while this is on.
- **Diamonds** option, `0` by default. A target the wallet is topped up to every frame rather than a
  one-off gift: spending comes off the grant first, lowering the setting hands back only what is
  above it, and saves are written with the grant subtracted out - so granted diamonds never become
  real progress. `Cheat_AddDiamonds` cannot say that.
- **Noclip**, off until a key is bound. Physics off and the body flown directly, with the view still
  on the head and the HUD still up. The pause menu, quicksave and quickload are refused while it is
  up. There is no console command for this and never was.
- **Freecam**, off until a key is bound. Activates `Cameras.Camera.Free`, a camera prototype the
  shipped game still carries, still binds F3 and F4 to in its input maps, and never reaches - the
  handlers those bindings name are gone from the retail binary. Correcting a documented dead end:
  the archetype is entity-library data, not a string in `Dunia.dll`, which is why the survey that
  concluded free-fly was editor-only could not see it.
- **FPS counter** option, off by default. Writes the `showFps` global directly, so it persists across
  restarts and is up before the console registers the variable.
- **Skip system detection** option, off by default. Cuts seconds off every launch by refusing WMI and
  caching DxDiag behind one redirected import in `systemdetection.dll`. The one option here that can
  crash on some machines, and the reason it is in DevTools rather than UFCP.
- **Overlay**, on **Home**. The command catalog on screen, with a search box, a category filter, the
  right control for each command's argument, and a note on hover. While it is open the game cannot
  see the mouse or keyboard, so a click is only a click. It draws with Dear ImGui, pinned at
  `v1.91.5`, cloned by CMake at configure time and compiled into the plugin - the first third-party
  dependency this project has taken on, and the reason a first configure now needs a network
  connection.
- **Windows from other plugins** in the overlay. `include/devtools_api.h` lets another FCSE plugin
  add a window with one call. Each time Home opens the overlay the windows are laid out side by side,
  and they can be dragged anywhere after that; each closes on its own, a bar lists the closed ones to
  open again, and closing the last gives the game its input back. A plugin built against a different
  Dear ImGui, or a title already taken, is refused in `fcse.log`. The same header lets a plugin post
  a line to the game's console, which runs at the end of the next frame.
- **Spawner tab** in the overlay. A button per vehicle - every land vehicle, boat and the hang
  glider, the DLC's ATV and Unimog, plus the Rover, both boats and the Unimog with each mounted gun -
  spawns one a few metres ahead of the player, facing the way they face. Soldiers too: both
  factions by class and Ubisoft's test soldiers, as a squad of 1 to 6 standing 25 m ahead, facing
  the player.
- **Change world** takes a world and the spawn point to arrive at, as travel needs, instead of a
  bare world name, which left the arrival position unset.
- **Test range** and its **Range** tab: `testrange`, a flat world with an arena per kind of fight,
  built from `range\`, and a button per scenario that clears the last one, takes you to its arena
  and spawns its soldiers on their posts. North of the hub is a field of the tall savannah grass that
  hides a crouched player, with a **Grass field** arena: riflemen at 20 m and 50 m. West of it is a
  grove of small acacias and bushes. Along the field's north edge runs a crest a metre high, grassed
  and then bare, with a tamarix bush on its bare top, and a **Grass crest** arena: a rifleman beyond
  each part and one beyond the bush.
- **Command API**, which the overlay is written against. One call runs a
  console line or a Lua chunk on the game thread, from anywhere, with developer-only commands
  reachable regardless of the option above; a catalog of 277 commands describes what to offer and
  what each takes. Only commands that still reach real code are listed - the survey that established
  which of the engine's 416 do is in the developer console page. Nothing here is a setting, and
  nothing appears in the Mod Configuration Menu.

### Changed
- **Needs FCSE 1.5.0.** Built for its plugin API 10; an older FCSE leaves this mod unloaded and says
  so in `fcse.log`.
- **Works under dgVoodoo and DLSS injectors:** the overlay, the AI view, the frame and GPU times and
  the remote control's screenshots draw and measure through the game itself, not by hooking Direct3D.

### Fixed
- **Dropping the last reference to an entity** called the engine's free with its argument in a
  register instead of on the stack, so it freed whatever the stack held, or nothing.
