// The wristwatch: raised on the Watch control.
#pragma once

namespace Wristwatch {

// Hooks the frame and the dispatcher. False, and logged, when this build lacks what it needs.
bool Install();

// The Fast-forward from the watch setting.
void SetFastForward(bool enabled);
bool FastForward();

}
