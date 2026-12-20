// A developer window in DevTools' overlay for lining the gun in hand's sights up by eye: the eye's
// offset and the gun's tilt and turn down the irons or the holo, changed live and read off as data keys. The
// changes are kept in memory only.
#pragma once

#include "gun_types.h"

namespace WeaponCustomization::SightsWindow {

// The window's body, for DevTools' overlay.
void Draw(void*);

// Game thread: the gun in hand has no sight to tune now.
void Clear();

// Game thread: the gun in hand's `sight` of `type` as built - the eye's right and rise in metres, the
// rise of the irons alone under the holo (`ironsUp`), and the tilt and turn in degrees. Takes the window's changes
// off.
void Publish(const GunTypes::GunType& type, GunTypes::Sight sight, float right, float up, float ironsUp,
             float tilt, float yaw);

// Game thread, once a frame: replaces `right` and `up`, the eye's offset in metres, by the window's,
// and writes the window's tilt and turn on `entity` and tells Aiming Overhaul when they were changed.
void Follow(void* entity, float& right, float& up);

}
