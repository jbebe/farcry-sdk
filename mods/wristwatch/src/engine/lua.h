// The engine's Lua.
#pragma once

namespace Wristwatch::Lua {

// False, and logged, when this build lacks the script system.
bool Install();

// Runs one chunk on the game thread; false when it did not run.
bool Run(const char* code);

}
