# Outpost Overhaul

Guard posts that change sides and fuller patrols: a post you clear is held by guards who leave you
alone until you stay away too long, and the roads carry patrols with every seat crewed, by car and on
foot.

- **Posts change sides.** Kill a guard post's garrison, by any means, and step within 50 m of it: the
  post is yours. The next time you come by, its guards are back and leave you and your buddies alone.
  They are still their faction's men: they do not fight for you, and a patrol or convoy that comes for
  you there gets no trouble from them.
- **Nothing lasts.** A post turns hostile again after 7 in-game days without a visit within 50 m, and
  at once if you kill one of its guards: the others turn on you.
- **The map shows which is which.** Hostile posts have red icons, friendly ones the game's own. With
  Map Overhaul installed the icons stay the game's own.
- **A count as you go.** Taking a post shows the game's own message at the top of the screen, "3/57
  Guard Posts on your side": the posts on your side now, in both parts of the country.
- **Fuller patrols.** Every seat of a patrol car is crewed. Patrols, guard posts and convoys are one
  faction and leave each other alone; all of them fight you.
- **Patrols on foot.** Half of the land patrols walk their road instead of driving it, 2 to 4
  soldiers each.
- **Civilians on the road.** A quarter of the patrols that drive are civilians: one or two people in
  a Wrangler, a Datsun or a big truck. Nobody shoots them, they shoot nobody, and they sound their
  horn as they pass you.

Each post's side is saved with the game. A game saved with the mod loads without it: the posts are
then the game's own again.

## Settings

In the **Mod Configuration** menu, and under `[OutpostOverhaul]` in `bin\fcse.ini`:

| Setting | Values | Default |
|---|---|---|
| ResetDays | 1 to 30 in-game days | 7 |
| FootShare | 0 to 100 percent of the land patrols | 50 |
| CivilianShare | 0 to 100 percent of the patrols that drive | 25 |

## Requirements

- **FCSE 1.5.0 or later**, on Far Cry 2 1.03 (Steam or GOG).
- **JackAll or the Vortex extension**, to install it. JackAll warns that the test range's files were
  left out; they are for DevTools' test range and are not needed to play.

## With other mods

A mod that also sets the patrols' crews or their seats (Redux, Realism+, Scubrah's Patch) changes the
same values, and the one installed later wins on each. One that crews the patrols with the other
faction's soldiers brings the fights between patrols and guard posts back.
