// The reload hold, the use press and the frame that applies the setup. See customization.h.
#include "customization.h"

#include "engine/frame.h"
#include "engine/hud.h"
#include "engine/input.h"
#include "engine/muzzle.h"
#include "engine/player.h"
#include "engine/properties.h"
#include "engine/sound.h"
#include "fcse_api.h"
#include "hint.h"
#include "hud.h"
#include "parts.h"
#include "selector.h"
#include "setup.h"
#include "sights.h"
#include "suppressor.h"

#include <windows.h>

#include <atomic>

namespace {
    constexpr uint32_t kReload = FCSE::Crc32("reload");
    // Bound to the release of the reload control, so that a hold can be told from a tap.
    constexpr uint32_t kReloadRelease = FCSE::Crc32("stop_reload_weapon_customization");
    constexpr uint32_t kUse = FCSE::Crc32("use");

    // Reload held this many milliseconds cycles the fire mode; let go sooner it reloads.
    constexpr ULONGLONG kHoldMilliseconds = 1000;
    // A press arrives once from each action map that binds it: presses this close are one.
    constexpr ULONGLONG kSamePressMilliseconds = 100;

    // A reload press the mod took for a possible hold: when it went down, whether the hold has cycled
    // the mode, and what the press answered, which its copies from other action maps repeat. A release
    // lost to a map change leaves it held until the next press.
    std::atomic<bool> g_reloadHeld{false};
    std::atomic<ULONGLONG> g_reloadAt{0};
    std::atomic<bool> g_reloadSpent{false};
    std::atomic<uint32_t> g_reloadAnswer{0};

    // When use was last pressed, and a press of it that asks the next frame to open the selector.
    std::atomic<ULONGLONG> g_useAt{0};
    std::atomic<bool> g_openRequested{false};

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

    // Whether a press arriving now is a copy of the one last seen at `at`; otherwise `at` becomes now.
    bool SamePress(std::atomic<ULONGLONG>& at) {
        const ULONGLONG now = GetTickCount64();
        if (now - at <= kSamePressMilliseconds) {
            return true;
        }
        at = now;
        return false;
    }

    // Ends a reload hold under way and a selector opening asked for.
    void ForgetPresses() {
        g_reloadHeld = false;
        g_openRequested = false;
    }

    // A press of reload: swallowed to wait for its release or hold when the gun in hand has fire modes
    // and is not jammed; otherwise the selector's say, which closes an open selector and keeps the reload.
    uint32_t OnReloadPress() {
        using namespace WeaponCustomization;
        if (SamePress(g_reloadAt)) {
            return g_reloadAnswer;
        }
        g_reloadSpent = false;
        const GunTypes::GunType* type = Setup::Type();
        const bool waits = !Selector::IsOpen() && type != nullptr && type->modes >= 2 &&
                           !Player::Jammed(Setup::Weapon());
        g_reloadHeld = waits;
        g_reloadAnswer = waits ? Selector::kTaken : Selector::Filter(kReload);
        return g_reloadAnswer;
    }

    // A press of use: closes an open selector, or asks for it to open when the gun in hand is of a known
    // type, its sights are down and nothing is in reach. The press itself goes on.
    void OnUsePress() {
        using namespace WeaponCustomization;
        if (SamePress(g_useAt)) {
            return;
        }
        if (Selector::IsOpen()) {
            Selector::Close();
        } else if (Setup::Type() != nullptr && !Player::SightsUp() && !Player::SomethingInReach()) {
            g_openRequested = true;
        }
    }

    uint32_t OnSignal(uint32_t signal) {
        using namespace WeaponCustomization;
        if (signal == kReload) {
            return OnReloadPress();
        }
        if (signal == kReloadRelease) {
            if (!g_reloadHeld.exchange(false)) {
                return signal;
            }
            return g_reloadSpent ? Selector::kTaken : kReload;
        }
        if (signal == kUse) {
            OnUsePress();
        }
        return Selector::Filter(signal);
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
        ForgetPresses();
        WeaponCustomization::Hud::Forget();
    }

    void Tick() {
        using namespace WeaponCustomization;
        const bool resumed = g_unloaded.exchange(false);
        Setup::Refresh(resumed);
        const bool bought = Setup::ReadOwned();
        Parts::Refresh();
        void* weapon = Player::GunInHand();
        if (weapon != Setup::Weapon() || resumed) {
            ForgetPresses();
            Selector::Close();
            Setup::Equip(weapon);
            if (weapon != nullptr) {
                Sound::Hold(Player::ClickOf(weapon).id);
                Sound::Hold(Suppressor::kToggleSound);
                Sights::Apply(weapon);
            }
        } else if (bought && weapon != nullptr) {
            Sights::Apply(weapon);
            Parts::Reapply(weapon);
        }
        Hint::Follow(Selector::IsOpen());
        Hud::Follow(weapon);
        if (weapon == nullptr) {
            ForgetPresses();
            return;
        }
        Fit(weapon);
        Sights::Follow(weapon);

        // Only a gun of a known type with something to change opens the selector.
        const bool known = Setup::Type() != nullptr;
        if (known && g_openRequested.exchange(false) && Setup::Keys(*Setup::Type()) != 0) {
            Selector::Open();
        }
        if (g_reloadHeld && !g_reloadSpent && GetTickCount64() - g_reloadAt >= kHoldMilliseconds) {
            g_reloadSpent = true;
            if (Setup::CycleMode(weapon)) {
                MainHud::ShowAsReload();
                const Player::Click click = Player::ClickOf(weapon);
                Sound::Play(click.id, click.type);
            }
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
    if (!Player::Install() || !MainHud::Install() || !Frame::Install(&Tick, &OnUnload)) {
        return false;
    }
    // The frame is hooked, so a refusal below would unload the plugin with it live: these only log.
    Input::Install(&OnSignal);
    Selector::Install();
    Muzzle::Install(&Setup::MuzzleSuppressed);
    Parts::Install();
    return true;
}

}

