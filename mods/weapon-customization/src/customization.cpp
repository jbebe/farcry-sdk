// The reload hold, the fire mode press and the frame that applies the setup. See customization.h.
#include "customization.h"

#include "engine/frame.h"
#include "engine/hud.h"
#include "engine/input.h"
#include "engine/muzzle.h"
#include "engine/pickup.h"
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
    // The fire mode control's signal, bound in common_weapons.
    constexpr uint32_t kFireMode = FCSE::Crc32("cycle_fire_mode");

    // Reload held this many milliseconds opens the selector; let go sooner it reloads. A hold found this much
    // older was not watched (the frames stopped, or its release was lost to a map change) and ends unanswered.
    constexpr ULONGLONG kHoldMilliseconds = 400;
    constexpr ULONGLONG kLostMilliseconds = 1500;
    // A press arrives once from each action map that binds it: presses this close are one.
    constexpr ULONGLONG kSamePressMilliseconds = 100;

    // A reload press the mod took for a possible hold: when it went down, and what the press answered,
    // which its copies from other action maps repeat. It is held until its release, or at most
    // kHoldMilliseconds: the frame then opens the selector or drops it, so a release lost to a map change,
    // the gun leaving the hands or a menu cannot leave it waiting.
    std::atomic<bool> g_reloadHeld{false};
    std::atomic<ULONGLONG> g_reloadAt{0};
    std::atomic<uint32_t> g_reloadAnswer{0};

    // When the fire mode control was last pressed, and a press of it that asks the next frame for the next mode.
    std::atomic<ULONGLONG> g_fireModeAt{0};
    std::atomic<bool> g_fireModeRequested{false};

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

    // A press of reload: swallowed to wait for its release or hold when the gun in hand has something to
    // change, its sights are down and it is not jammed; otherwise the selector's say, which closes an open
    // selector and keeps the reload.
    uint32_t OnReloadPress() {
        using namespace WeaponCustomization;
        if (SamePress(g_reloadAt)) {
            return g_reloadAnswer;
        }
        const GunTypes::GunType* type = Setup::Type();
        const bool waits = !Selector::IsOpen() && type != nullptr && Setup::Keys() != 0 &&
                           !Player::SightsUp() && !Player::Jammed(Setup::Weapon());
        g_reloadHeld = waits;
        g_reloadAnswer = waits ? Selector::kTaken : Selector::Filter(kReload);
        return g_reloadAnswer;
    }

    uint32_t OnSignal(uint32_t signal) {
        if (signal == kReload) {
            return OnReloadPress();
        }
        if (signal == kReloadRelease) {
            return g_reloadHeld.exchange(false) ? kReload : signal;
        }
        if (signal == kFireMode && !SamePress(g_fireModeAt)) {
            g_fireModeRequested = true;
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
        const char* donor = Setup::InHand().suppressor ? Suppressor::DonorFor(type->shot) : nullptr;
        Properties::Use(weapon, Setup::Burst(), donor);
    }

    // Set as the world unloads: the loaded game can hold another save's player and gun at the same
    // addresses, so the next frame takes the gun in hand up again. A press under way ends there.
    std::atomic<bool> g_unloaded{false};

    void OnUnload() {
        g_unloaded = true;
        g_reloadHeld = false;
        g_fireModeRequested = false;
        WeaponCustomization::Sights::Forget();
        WeaponCustomization::Hud::Forget();
    }

    // Aiming Overhaul says whether it can draw sights, from any thread: one byte, 1 when it can.
    void __cdecl OnSightsDrawn(const char*, const void* data, size_t size, void*) {
        WeaponCustomization::Setup::SetSightsDrawn(size >= 1 && *static_cast<const uint8_t*>(data) != 0);
    }

    void Tick() {
        using namespace WeaponCustomization;
        const bool resumed = g_unloaded.exchange(false);
        const bool bought = Setup::ReadOwned();
        Parts::Refresh(bought || resumed);
        void* weapon = Player::GunInHand();
        if (weapon != Setup::Weapon() || resumed) {
            g_reloadHeld = false;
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
            g_reloadHeld = false;
            return;
        }
        Fit(weapon);
        Sights::Follow(weapon);

        const bool known = Setup::Type() != nullptr;
        if (g_reloadHeld) {
            const ULONGLONG held = GetTickCount64() - g_reloadAt;
            if (held >= kHoldMilliseconds) {
                g_reloadHeld = false;
                if (held < kLostMilliseconds && known && Setup::Keys() != 0) {
                    Selector::Open();
                }
            }
        }
        if (g_fireModeRequested.exchange(false) && Setup::CycleMode(weapon)) {
            MainHud::ShowAsReload();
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
    if (!Player::Install() || !MainHud::Install() || !Frame::Install(&Tick, &OnUnload)) {
        return false;
    }
    // The frame is hooked, so a refusal below would unload the plugin with it live: these only log.
    Input::Install(&OnSignal);
    Selector::Install();
    Muzzle::Install(&Setup::MuzzleSuppressed);
    Pickup::Install(&Setup::MarkBare, &Setup::Forget);
    Parts::Install();
    FCSE::ApiPointer()->Listen("AimingOverhaul.SightsDrawn", &OnSightsDrawn, nullptr);
    return true;
}

}

