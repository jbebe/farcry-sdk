// Map Overhaul's plugin, for what the layer's data cannot do. See README.md.
#include "compass.h"
#include "fcse_api.h"
#include "fold.h"
#include "gps.h"
#include "level.h"
#include "markers.h"
#include "read.h"
#include "receiver.h"

extern "C" __declspec(dllexport) bool FCSE_Load(const FCSE_PluginAPI* api) {
    if (api->apiVersion != FCSE_API_VERSION || !FCSE::Bind(api)) {
        return false;
    }
    const bool gps = MapOverhaul::Gps::Install();
    const bool level = MapOverhaul::Level::Install();
    const bool markers = MapOverhaul::Markers::Install();
    const bool receiver = MapOverhaul::Receiver::Install();
    // Reading close turns the sheet through the hold, and folding and the compass run on its hooks, so they wait
    // on it.
    if (level) {
        MapOverhaul::Compass::Install();
        MapOverhaul::Fold::Install();
        MapOverhaul::Read::Install();
    }
    return gps || level || markers || receiver;
}
