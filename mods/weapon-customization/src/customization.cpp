// The Weapon customization key. See customization.h.
#include "customization.h"

#include "engine/frame.h"
#include "engine/input.h"
#include "engine/muzzle.h"
#include "engine/player.h"
#include "engine/properties.h"
#include "engine/sound.h"
#include "fcse_api.h"
#include "parts.h"
#include "selector.h"
#include "setup.h"
#include "sights.h"
#include "suppressor.h"

#include <windows.h>

#include <atomic>

namespace {
    // The key's press and release; the control is bound to both so that a hold can be told from a tap.
    constexpr uint32_t kPress = FCSE::Crc32("start_weapon_customization");
    constexpr uint32_t kRelease = FCSE::Crc32("stop_weapon_customization");

    // Let go inside this many milliseconds the key was tapped; still down at this many it was held.
    constexpr ULONGLONG kTapMilliseconds = 250;
    constexpr ULONGLONG kHoldMilliseconds = 2000;
    // A press arrives once from each action map that binds it: presses this close are one.
    constexpr ULONGLONG kSamePressMilliseconds = 100;

    // Whether the key is down, when it went down, whether this press has done its work, and a tap
    // waiting for the frame. A release lost to a map change leaves it down until the next press.
    std::atomic<bool> g_down{false};
    std::atomic<ULONGLONG> g_pressedAt{0};
    std::atomic<bool> g_spent{false};
    std::atomic<bool> g_tapped{false};

    // What number keys 1 to 3 of the selector do: change the setup, then redo what it affects.
    struct Choice {
        bool (*change)(void* weapon);
        void (*redo)(void* weapon);
    };
    constexpr Choice kChoices[] = {
        {&WeaponCustomization::Setup::ToggleSuppressor, &WeaponCustomization::Parts::Reapply},
        {&WeaponCustomization::Setup::ToggleLaser, &WeaponCustomization::Sights::Apply},
        {&WeaponCustomization::Setup::CycleSight, &WeaponCustomization::Sights::Apply},
    };

    uint32_t OnSignal(uint32_t signal) {
        const ULONGLONG now = GetTickCount64();
        if (signal == kPress && (!g_down.exchange(true) || now - g_pressedAt > kSamePressMilliseconds)) {
            g_pressedAt = now;
            g_spent = WeaponCustomization::Selector::IsOpen();
            WeaponCustomization::Selector::Close();
        } else if (signal == kRelease && g_down.exchange(false)) {
            g_tapped = !g_spent && GetTickCount64() - g_pressedAt < kTapMilliseconds;
        }
        return WeaponCustomization::Selector::Filter(signal);
    }

    // Points the strategy of the gun in hand at the properties its setup asks for, every frame: the
    // strategy is made again whenever its gun is.
    void Fit(void* weapon) {
        using namespace WeaponCustomization;
        const GunTypes::GunType* type = Setup::Type();
        if (type == nullptr) {
            return;
        }
        const char* donor = Setup::SuppressorOn(*type) ? Suppressor::DonorFor(type->shot) : nullptr;
        Properties::Use(weapon, Setup::Burst(), donor);
    }

    // Set as the world unloads: the loaded game can hold another save's player and gun at the same
    // addresses, so the next frame takes the gun in hand up again. A press under way ends there.
    std::atomic<bool> g_unloaded{false};

    void OnUnload() {
        g_unloaded = true;
        g_down = false;
        g_tapped = false;
    }

    void Tick() {
        using namespace WeaponCustomization;
        const bool resumed = g_unloaded.exchange(false);
        Setup::Refresh(resumed);
        Parts::Refresh();
        void* weapon = Player::GunInHand();
        if (weapon != Setup::Weapon() || resumed) {
            Selector::Close();
            Setup::Equip(weapon);
            if (weapon != nullptr) {
                Sound::Hold(Player::ClickOf(weapon).id);
                Sound::Hold(Suppressor::kToggleSound);
                Sights::Apply(weapon);
            }
        }
        if (weapon == nullptr) {
            g_down = false;
            g_tapped = false;
            return;
        }
        Fit(weapon);
        Sights::Follow(weapon);

        // Only a gun of a known type has options to open the selector for.
        const bool known = Setup::Type() != nullptr;
        if (known && g_down && !g_spent && GetTickCount64() - g_pressedAt >= kHoldMilliseconds) {
            g_spent = true;
            Selector::Open();
        }
        if (g_tapped.exchange(false) && Setup::CycleMode(weapon)) {
            const Player::Click click = Player::ClickOf(weapon);
            Sound::Play(click.id, click.type);
        }
        const int choice = Selector::TakeChoice();
        if (known && choice >= 1 && kChoices[choice - 1].change(weapon)) {
            kChoices[choice - 1].redo(weapon);
            Sound::Play(Suppressor::kToggleSound, Suppressor::kToggleSoundType);
        }
    }
}

namespace WeaponCustomization {

bool Install() {
    if (!Player::Install() || !Frame::Install(&Tick, &OnUnload)) {
        return false;
    }
    // The frame is hooked, so a refusal below would unload the plugin with it live: these only log.
    Input::Install(&OnSignal);
    Muzzle::Install(&Setup::MuzzleReach);
    Parts::Install();
    return true;
}

}

