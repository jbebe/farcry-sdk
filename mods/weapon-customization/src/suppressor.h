// The suppressor: the sounds a suppressed gun fires with and how far soldiers hear it, borrowed from
// stock suppressed guns, and the sound of fitting it.
#pragma once

#include "gun_types.h"

#include <cstdint>

namespace WeaponCustomization::Suppressor {

// The sound played once when the suppressor is fitted or taken off, and its type.
inline constexpr uint32_t kToggleSound = 0x00456BBD;
inline constexpr int32_t kToggleSoundType = 9;

// The archetype whose fire sounds and muzzle stims a suppressed gun that fires this way takes, as the
// installed data has them: the MP5's, or the Makarov 6P9's. A string with static storage.
const char* DonorFor(GunTypes::Shot shot);

}
