// The diamond receiver on the belt, heard and never seen, in place of the GPS's diamond light: while the map, the
// compass or the monocular is out it beeps for the nearest diamond case still to open within 50 m, 20 a minute at
// that range and 130 a minute at the case, and keeps quiet while the game is paused. See docs/docs/design/map.md.
#pragma once

namespace MapOverhaul::Receiver {

bool Install();

}
