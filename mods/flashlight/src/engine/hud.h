// Magma objects a loaded UI package exports by name, and the calls the HUD drives its groups with.
#pragma once

#include <cstdint>

namespace Flashlight::Hud {

// Called when R shows the whole HUD, with the seconds it stays up.
using ShownFn = void (*)(float seconds);

// Logs what this build lacks; without the Magma calls Find finds nothing.
void Install(ShownFn onShown);

// The live object exported under the name whose magma::Id is `id`, or null while no loaded package
// exports it.
void* Find(uint32_t id);

void SetVisible(void* element, bool visible);

// Jumps `area`'s timeline to `frame` and plays it from there, as the HUD shows and hides its groups.
void PlayFrom(void* area, int frame);

}
