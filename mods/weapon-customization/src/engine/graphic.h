// A gun's CGraphicComponent: the models it draws, and the three places the engine sets whether each
// one is drawn.
#pragma once

#include <cstdint>

namespace WeaponCustomization::Graphic {

// What the plugin wants of the model of `component` named by the hash `name`: -1 to leave it to the
// engine, else 0 for hidden and 1 for drawn. `engineCall` is true when the engine is showing or hiding
// the model itself, as a scope picture does.
using WantFn = int (*)(const uint8_t* component, uint32_t name, bool engineCall);

// Called when the engine has made all the models of `component`, before they are set.
using MadeFn = void (*)(const uint8_t* component);

// Makes every show and hide the engine does, and every set it restores from a save, come out as
// `want` says, and sets each component's models once they are made. False, and logged, when a
// call is missing from this build.
bool Install(WantFn want, MadeFn made);

// Sets each model of `component` to what `want` says of it.
void Apply(uint8_t* component);

}
