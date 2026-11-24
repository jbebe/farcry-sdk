// The list of answers on the HUD: the rows hud_build.py adds to hud.mgb, filled from the bottom up.
#pragma once

#include <string>
#include <vector>

namespace DialogSystem::Choices {

// As many as hud_build.py's ROWS.
constexpr size_t kMaxRows = 6;

// Shows `rows`, at most kMaxRows, the first one lit. False while the HUD lacks the list.
bool Show(const std::vector<std::wstring>& rows);

// Lights row `row` of those shown, and dims the rest.
void Light(int row);

void Hide();

}
