// The floating tutorial hint that names the keys the selector's gun takes while it is open.
#pragma once

namespace WeaponCustomization::Hint {

// Once a frame on the game thread: shows the hint for the gun in hand's type while `open`, takes it
// down when `open` ends or the gun's type is not known.
void Follow(bool open);

}
