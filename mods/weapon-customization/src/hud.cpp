// The weapon panel's bullet icon. See hud.h.
#include "hud.h"

#include "dunia/inventory.h"
#include "dunia/magma.h"
#include "fcse_api.h"
#include "gun_types.h"
#include "setup.h"

#include <array>
#include <excpt.h>

namespace {
    // The icons in the HUD's package, by bullets shown and export id: the stock image, three and one.
    struct Icon {
        int bullets;
        uint32_t id;
    };
    constexpr std::array<Icon, 3> kIcons = {{{4, FCSE::Crc32("WC_FIREMODE_FOUR")},
                                             {3, FCSE::Crc32("WC_FIREMODE_THREE")},
                                             {1, FCSE::Crc32("WC_FIREMODE_ONE")}}};

    // The bullets shown, 0 for none set, and the elements they were set on, so that a package loaded again
    // is set again.
    int g_applied = 0;
    std::array<void*, kIcons.size()> g_found = {};
    bool g_missingLogged = false;

    // Whether `weapon` fires a round a pull, by the engine; false where its pointers do not hold.
    bool OnePerPull(const void* weapon) {
        __try {
            return Dunia::CWeapon::IsFireModeNotFullAuto(static_cast<const uint8_t*>(weapon)) != 0;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
    }

    // The bullets `weapon` shows: its fire mode's burst when the mod gives it fire modes, else its own; the
    // stock four with no gun in hand, as a mounted gun's panel shows.
    int BulletsOf(const void* weapon) {
        using namespace WeaponCustomization;
        if (weapon == nullptr) {
            return 4;
        }
        const GunTypes::GunType* type = Setup::Type();
        if (type == nullptr || type->modes < 2) {
            return OnePerPull(weapon) ? 1 : 4;
        }
        const int burst = Setup::Burst();
        return burst == 0 ? 4 : burst == 1 ? 1 : 3;
    }
}

namespace WeaponCustomization::Hud {

void Follow(void* weapon) {
    std::array<void*, kIcons.size()> found = {};
    for (size_t i = 0; i < kIcons.size(); ++i) {
        found[i] = Dunia::magma::GenericObject::Find(&kIcons[i].id);
    }
    // No package: the one loaded next, perhaps where this one was, is set again.
    if (found[0] == nullptr) {
        g_applied = 0;
        return;
    }
    if (found[1] == nullptr || found[2] == nullptr) {
        if (!g_missingLogged) {
            g_missingLogged = true;
            FCSE::Logf("hud: the HUD's package has no three-bullet or one-bullet icon; the layer is not installed");
        }
        return;
    }
    const int wanted = BulletsOf(weapon);
    if (wanted == g_applied && found == g_found) {
        return;
    }
    for (size_t i = 0; i < kIcons.size(); ++i) {
        Dunia::magma::Element::SetVisible(found[i], nullptr, kIcons[i].bullets == wanted);
    }
    g_found = found;
    g_applied = wanted;
}

void Forget() { g_applied = 0; }

}
