// The objective HUD: the messages the game shows at the top of the screen.
#pragma once

namespace OutpostOverhaul::Hud {

// Logs when this build lacks the message's call; Message then shows nothing.
void Install();

// Shows the string table's string `key` of `section` as a message with the guard post's icon, for as long
// and with the sound the game gives its own.
void Message(const char* section, const char* key);

}
