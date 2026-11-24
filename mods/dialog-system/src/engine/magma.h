// Magma objects a loaded UI package exports by name, and the calls the list of answers is drawn with.
#pragma once

#include <cstdint>

namespace DialogSystem::Magma {

// False when the calls were not found in this build.
bool Install();

// The object exported as `name`, or null while no loaded package exports it.
void* Find(const char* name);

void SetVisible(void* element, bool visible);

// A Text element's string.
void SetText(void* element, const wchar_t* text);

// How wide a Text element's string draws, in the element's own units.
int TextWidth(void* element);

// Moves an Area's timeline to `frame`, without running its keyframes' actions. Only its visible
// elements follow.
void SetFrame(void* area, uint32_t frame);

}
