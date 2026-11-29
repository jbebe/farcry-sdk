// The sheet held level while the map is out: once the player's body is posed, the hands are turned back about
// the eye by the view's pitch and the arms bent to reach them, so the sheet in the left hand keeps its place
// against a level view while the view looks up and down. Open, the right hand holds the sheet's right edge as
// the left holds the left one, mirrored. The map's update and the posing hooked here also drive the fold
// (fold.h). See docs/docs/design/map.md.
#pragma once

namespace MapOverhaul::Level {

bool Install();

}
