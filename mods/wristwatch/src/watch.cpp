// The wristwatch: raised on the Watch control.
#include "watch.h"

#include "engine/frame.h"
#include "engine/input.h"
#include "engine/player.h"
#include "engine/world.h"
#include "fcse_api.h"
#include "protect.h"
#include "raise.h"
#include "skip.h"
#include "worn.h"

#include <atomic>
#include <cstdint>

namespace {
    constexpr uint32_t kToggleSignal = FCSE::Crc32("toggle_watch");

    // Set on the dispatcher, spent on the frame.
    std::atomic<bool> g_pressed{false};

    std::atomic<bool> g_fastForward{true};

    void Tick(float seconds) {
        uint8_t* pawn = Wristwatch::Player::Pawn();
        if (Wristwatch::Player::Local() == nullptr) {
            g_pressed = false;
        } else {
            const bool pressed = g_pressed.exchange(false);
            if (pressed && !Wristwatch::Raise::Up()) {
                Wristwatch::Raise::SetDialWanted(Wristwatch::Skip::DialAllowed(pawn));
            }
            Wristwatch::Raise::Tick(seconds, pressed, pawn);
            Wristwatch::Worn::Tick(seconds, pawn);
        }
        Wristwatch::Skip::Tick(seconds, pawn);
        Wristwatch::Protect::Tick();
    }

    uint32_t OnSignal(uint32_t signal) {
        if (signal == kToggleSignal) {
            g_pressed = true;
        }
        return Wristwatch::Raise::Filter(signal);
    }

    void OnUnloadWorld() {
        Wristwatch::Worn::Forget();
        Wristwatch::Skip::Forget();
        Wristwatch::Raise::Forget();
        Wristwatch::Protect::Forget();
    }
}

namespace Wristwatch {

bool Install() {
    if (!Player::Install() || !Frame::Install(&Tick)) {
        return false;
    }
    Input::Install(&OnSignal);
    World::Install(&OnUnloadWorld);
    Worn::Install();
    Raise::Install();
    Skip::Install();
    Protect::Install();
    return true;
}

void SetFastForward(bool enabled) { g_fastForward = enabled; }

bool FastForward() { return g_fastForward; }

}
