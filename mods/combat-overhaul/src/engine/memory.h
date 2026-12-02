// Reading the engine's objects and hooking its functions.
#pragma once

#include "fcse_api.h"

#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <unordered_map>

namespace CombatOverhaul {

// The value of type T at `offset` into an engine object.
template <class T>
T Read(const void* object, ptrdiff_t offset) {
    return *reinterpret_cast<const T*>(static_cast<const uint8_t*>(object) + offset);
}

template <class T>
void Write(void* object, ptrdiff_t offset, T value) {
    *reinterpret_cast<T*>(static_cast<uint8_t*>(object) + offset) = value;
}

// The three floats at `offset` into an engine object.
inline const float* Vec3(const void* object, ptrdiff_t offset) {
    return reinterpret_cast<const float*>(static_cast<const uint8_t*>(object) + offset);
}

// The most objects a feature's map holds before it forgets them all, since dead ones are erased only
// as the world unloads (ForgetOnUnload).
inline constexpr size_t kMostRemembered = 512;

// An engine object's entry in a feature's map, keyed by its address or its id.
template <typename Key, typename T>
T& Remember(std::unordered_map<Key, T>& objects, const std::type_identity_t<Key>& key) {
    if (objects.size() > kMostRemembered) {
        objects.clear();
    }
    return objects[key];
}

// Hooks the engine function `site`, keeping what it called in `original`. False when the function
// was not found, which is not logged here, or when FCSE refused it, which FCSE logs.
template <class Fn>
bool Hook(const FCSE::Relocation<Fn>& site, Fn detour, Fn* original) {
    return site && FCSE::ApiPointer()->Hook(reinterpret_cast<void*>(site.address()),
                                            reinterpret_cast<void*>(detour),
                                            reinterpret_cast<void**>(original));
}

// CXGame::UnloadWorld, which frees every entity of the world, a save loaded over it among them.
using UnloadWorldFn = void(__fastcall*)(void* game, void* unused);
inline FCSE::Relocation<UnloadWorldFn> UnloadWorld{FCSE::Uplay(0x00658AF0)};

// Hooks the world's unload to clear `maps`, a feature's engine objects kept by address, before the game
// frees them, so a later object at one's address starts afresh. False as Hook is.
template <auto&... maps>
bool ForgetOnUnload() {
    static UnloadWorldFn original = nullptr;
    struct Detour {
        static void __fastcall Run(void* game, void* unused) {
            (maps.clear(), ...);
            original(game, unused);
        }
    };
    return Hook(UnloadWorld, &Detour::Run, &original);
}

// The engine's free, for memory it handed out.
inline FCSE::Relocation<void(__cdecl*)(const void* memory)> EngineFree{FCSE::Uplay(0x00228AD0)};

// Points the absolute memory operand `operand` bytes into the code at `site` at `value`, so the
// instruction reads the plugin's float instead of a constant the game shares. False as Hook is.
inline bool RedirectOperand(const FCSE::Relocation<uint8_t*>& site, ptrdiff_t operand,
                            float* value) {
    return site && FCSE::ApiPointer()->Patch(site.get() + operand, &value, sizeof(value));
}

}
