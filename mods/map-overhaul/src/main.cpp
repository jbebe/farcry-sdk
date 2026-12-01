// Map Overhaul's plugin, for what the layer's data cannot do. See README.md.
#include "compass.h"
#include "fcse_api.h"
#include "fold.h"
#include "gps.h"
#include "level.h"
#include "markers.h"
#include "paper.h"
#include "read.h"
#include "receiver.h"

extern "C" __declspec(dllexport) bool FCSE_Load(const FCSE_PluginAPI* api) {
    if (api->apiVersion != FCSE_API_VERSION || !FCSE::Bind(api)) {
        return false;
    }
    const bool gps = MapOverhaul::Gps::Install();
    const bool level = MapOverhaul::Level::Install();
    const bool markers = MapOverhaul::Markers::Install();
    const bool paper = MapOverhaul::Paper::Install();
    // Reading close turns the sheet through the hold, folding and the compass run on its hooks, and the receiver
    // beeps only while folding has the map out, so they wait on it.
    if (level) {
        MapOverhaul::Compass::Install();
        MapOverhaul::Fold::Install();
        MapOverhaul::Read::Install();
        MapOverhaul::Receiver::Install();
    }
    return gps || level || markers || paper;
}
