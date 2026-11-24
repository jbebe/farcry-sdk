// The engine's Lua 4.1: global functions of our own, their arguments, and running a chunk.
#pragma once

#include <cstdint>
#include <string>

namespace DialogSystem::Lua {

using CFunction = int(__cdecl*)(void* state);

// Registers every function added with Add, each time the engine registers its own helpers. Call
// once from FCSE_Load, after the Adds. False, and logged, when the engine's sites are missing.
bool Install();

void Add(const char* name, CFunction fn);

// Argument `index`, counted from 1, as text; a number arrives as its text. Null when it is missing or
// of another type.
const char* String(void* state, int index);

// Argument `index` as an entity id, which Lua carries as a decimal string. 0 when it is not one.
uint64_t EntityId(void* state, int index);

// Pushes `text` as the function's result; the function then returns 1.
void Push(void* state, const char* text);

// Runs `code` as a chunk. Game thread only. False when it did not run or raised an error.
bool Run(const std::string& code);

}
