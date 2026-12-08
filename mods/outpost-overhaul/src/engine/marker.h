// CMapElementComponent: the icon names a map marker draws by.
#pragma once

namespace OutpostOverhaul::Marker {

// False, and logged, when this build lacks ResetMarkerArchetype.
bool Install();

// Names the icon of `slot` (0 archMapEnabled, 1 archMapAvailable) of the entity's marker, calling the
// engine only when the name differs.
void SetIcon(void* entity, unsigned slot, const char* name);

// Whether Map Overhaul's plugin is loaded, as found on the first call: its map keeps the game's own icons.
bool MapOverhaulLoaded();

}
