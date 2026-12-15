// The suppressor. See suppressor.h.
#include "suppressor.h"

namespace WeaponCustomization::Suppressor {

const char* DonorFor(GunTypes::Shot shot) {
    return shot == GunTypes::Shot::Automatic ? "weapons.Primary.MP5" : "weapons.Secondary.SilencedMakarov_6P9";
}

}
