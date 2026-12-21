// The accessory selector. See selector.h.
#include "selector.h"

#include "fcse_api.h"

#include <windows.h>

#include <array>
#include <atomic>
#include <cstring>

namespace {
    // The weapon slots' signals, whichever keys the player bound to them.
    constexpr uint32_t kSlots[] = {
        FCSE::Crc32("select_hand_to_hand_weapon"),
        FCSE::Crc32("select_secondary_weapon"),
        FCSE::Crc32("select_primary_weapon"),
        FCSE::Crc32("select_special_weapon"),
    };

    // What the player does that closes it and goes no further: another gun asked for, aiming, firing,
    // sprinting.
    constexpr uint32_t kClosers[] = {
        FCSE::Crc32("select_previous_weapon"), FCSE::Crc32("select_next_weapon"),
        FCSE::Crc32("startironsight"),         FCSE::Crc32("startshooting"),
        FCSE::Crc32("lock_sprint"),            FCSE::Crc32("sprint"),
    };

    // What closes it and still does its own work: reloading, healing, a grenade, a gadget, the map or
    // monocular, dropping the gun, the pause menu, Inventory Overhaul's notebook, and leaving or
    // changing a passenger seat.
    constexpr uint32_t kLeavers[] = {
        FCSE::Crc32("reload"),      FCSE::Crc32("heal"),           FCSE::Crc32("throw_grenade"),
        FCSE::Crc32("usegadget"),   FCSE::Crc32("map"),            FCSE::Crc32("draw_monocular"),
        FCSE::Crc32("drop_item"),   FCSE::Crc32("show_pausemenu"), FCSE::Crc32("toggle_notebook"),
        FCSE::Crc32("exitvehicle"), FCSE::Crc32("change_seat"),
    };

    // The keyboard's number keys the selector reads, 1 to 3.
    constexpr std::array<int, 3> kNumberKeys = {'1', '2', '3'};

    std::atomic<bool> g_open{false};

    // Each number key's state as of the last frame, so a press is told from a hold.
    std::array<bool, kNumberKeys.size()> g_wasDown{};

    // A number key a scripted run presses without the keyboard: "key 1" to "key 3" on this channel.
    constexpr char kChannel[] = "weaponcustomization";
    std::atomic<int> g_sent{0};

    void OnMessage(const char*, const void* data, size_t size, void*) {
        const char* text = static_cast<const char*>(data);
        const size_t length = strnlen(text, size);
        if (length == 5 && std::memcmp(text, "key ", 4) == 0 && text[4] >= '1' && text[4] <= '3') {
            g_sent = text[4] - '0';
        } else {
            FCSE::Logf("%s: unknown message '%.*s'", kChannel, static_cast<int>(length), text);
        }
    }

    // Tells Aiming Overhaul the selector opened or closed, once per change.
    void Announce(bool open) {
        if (g_open.exchange(open) != open) {
            const uint8_t state = open ? 1 : 0;
            FCSE::ApiPointer()->Send("AimingOverhaul.Inspect", &state, 1);
        }
    }

    bool Down(int key) { return (GetAsyncKeyState(key) & 0x8000) != 0; }

    bool Focused() {
        DWORD process = 0;
        GetWindowThreadProcessId(GetForegroundWindow(), &process);
        return process == GetCurrentProcessId();
    }
}

namespace WeaponCustomization::Selector {

void Install() {
    if (!FCSE::ApiPointer()->Listen(kChannel, &OnMessage, nullptr)) {
        FCSE::Logf("%s: could not listen", kChannel);
    }
}

void Open() {
    // A number key already down as it opens is not a choice.
    for (size_t i = 0; i < kNumberKeys.size(); ++i) {
        g_wasDown[i] = Down(kNumberKeys[i]);
    }
    g_sent = 0;
    Announce(true);
}

void Close() { Announce(false); }

bool IsOpen() { return g_open; }

int TakeChoice() {
    if (!g_open) {
        return 0;
    }
    int chosen = 0;
    const bool reading = Focused();
    for (size_t i = 0; i < kNumberKeys.size(); ++i) {
        const bool down = Down(kNumberKeys[i]);
        if (reading && down && !g_wasDown[i] && chosen == 0) {
            chosen = static_cast<int>(i) + 1;
        }
        g_wasDown[i] = down;
    }
    const int sent = g_sent.exchange(0);
    return chosen != 0 ? chosen : sent;
}

uint32_t Filter(uint32_t signal) {
    if (!g_open) {
        return signal;
    }
    for (const uint32_t slot : kSlots) {
        if (signal == slot) {
            return kTaken;
        }
    }
    for (const uint32_t closer : kClosers) {
        if (signal == closer) {
            Close();
            return kTaken;
        }
    }
    for (const uint32_t leaver : kLeavers) {
        if (signal == leaver) {
            Close();
        }
    }
    return signal;
}

}
