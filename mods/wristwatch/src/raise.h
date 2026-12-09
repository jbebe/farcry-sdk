// Raising and lowering the stock Watch gadget through the game's own inventory and state machine.
#pragma once

#include <cstdint>

namespace Wristwatch::Raise {

// False, and logged, when this build lacks what raising needs.
bool Install();

// Once a frame, with the player's pawn or null: the toggle press if there was one, spent here.
void Tick(float seconds, bool pressed, uint8_t* pawn);

// Lets go of the raise with no engine call, as its world is unloaded.
void Forget();

// The input signal as the game is to see it: `usegadget` becomes a signal nobody knows while our raise is up.
uint32_t Filter(uint32_t signal);
// Whether `usegadget` was pressed since the last call.
bool TakeConfirm();

// Whether the watch is raised, ours or a bed's; and whether it is ours.
bool Up();
bool Ours();
// Whether the raised watch has its dial open, the dial's angle, and its offset ahead of now, radians.
bool DialOpen();
float DialAngle();
float DialOffset();
// Whether our next raise puts the dial in the hand rather than only the watch.
void SetDialWanted(bool wanted);
// Lowers our raised watch on the next frames; does nothing when it is not up and ours.
void Lower();

}
