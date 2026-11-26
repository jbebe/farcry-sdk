// Detours a function FCSE found, keeping the original to call.
#pragma once

#include "fcse_api.h"

namespace WildlifeOverhaul {

template <typename Fn>
bool HookSite(FCSE::Relocation<Fn>& site, Fn detour, Fn& original) {
    return FCSE::ApiPointer()->Hook(reinterpret_cast<void*>(site.address()), reinterpret_cast<void*>(detour),
                                    reinterpret_cast<void**>(&original));
}

}
