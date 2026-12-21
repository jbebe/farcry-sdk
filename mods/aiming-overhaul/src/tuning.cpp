// The sway down the sights, dirt in the eye, being hit, and each weapon's place and shot shake, and
// the window and file they are kept in. See tuning.h.
#include "tuning.h"

#include "dirt.h"
#include "engine/aim.h"
#include "fcse_api.h"
#include "health.h"
#include "hit.h"
#include "shot_shake.h"
#include "sway.h"

#include "imgui.h"

#include <windows.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <charconv>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>

namespace {
    using AimingOverhaul::Tuning::DirtLook;
    using AimingOverhaul::Tuning::HitLook;
    using AimingOverhaul::Tuning::HealthLook;
    using AimingOverhaul::Tuning::MovingLook;
    using AimingOverhaul::Tuning::SightsLook;
    using AimingOverhaul::Tuning::Values;

    template <class T>
    struct Parameter {
        // The key in the file.
        const char* key;
        const char* label;
        float T::*member;
        float min;
        float max;
        // The printf format, which carries its unit.
        const char* format;
        // A heading drawn above this slider, where a group starts.
        const char* heading = nullptr;
    };

    // The sights' section in the file, and its values.
    constexpr const char* kSights = "Down the sights";
    constexpr Parameter<SightsLook> kSightParameters[] = {
        {"SwayStanding", "Sway standing", &SightsLook::standing, 0.0f, 1.5f, "%.2fx"},
        {"SwayCrouched", "Sway crouched", &SightsLook::crouched, 0.0f, 1.5f, "%.2fx"},
        {"AimZoom", "Aim zoom", &SightsLook::zoom, 1.0f, 1.3f, "%.2fx"},
        {"ScopeBlur", "Scope blur", &SightsLook::scopeBlur, 0.3f, 3.0f, "%.1f s"},
        {"SurroundingsBlur", "Surroundings blur", &SightsLook::surroundingsBlur, 1.0f, 15.0f, "%.1f px at 1080p"},
        {"SurroundingsBrightness", "Surroundings brightness", &SightsLook::surroundingsBrightness, 0.5f, 1.0f,
         "%.2fx"},
        {"ScopeInertia", "Scope inertia", &SightsLook::scopeInertia, 0.0f, 2.0f, "%.2fx"},
        {"FocusZoom", "Focus zoom", &SightsLook::focusZoom, 1.0f, 3.0f, "%.2fx"},
        {"FocusTime", "Focus time", &SightsLook::focusTime, 0.5f, 4.0f, "%.1f s"},
        {"FocusDarkness", "Focus darkness", &SightsLook::focusDarkness, 0.0f, 1.0f, "%.2f"},
    };
    SightsLook g_sights;

    // Dirt in the eye's section in the file, and its values.
    constexpr const char* kDirt = "Dirt in the eye";
    constexpr Parameter<DirtLook> kDirtParameters[] = {
        {"Size", "Dirt size", &DirtLook::size, 0.05f, 0.8f, "%.2f of the screen"},
        {"Darkness", "Dirt darkness", &DirtLook::darkness, 0.0f, 1.0f, "%.2f"},
        {"Blur", "Dirt blur", &DirtLook::blur, 0.0f, 30.0f, "%.1f px at 1080p"},
        {"Clear", "Dirt clears in", &DirtLook::clear, 0.5f, 10.0f, "%.1f s"},
        {"Range", "Dirt thrown from", &DirtLook::range, 0.2f, 5.0f, "%.1f m"},
    };
    DirtLook g_dirt;

    // Being hit's section in the file, and its values.
    constexpr const char* kHit = "Being hit";
    constexpr Parameter<HitLook> kHitParameters[] = {
        {"Back", "Punch back", &HitLook::back, 0.0f, 0.2f, "%.3f m"},
        {"Down", "Punch tips down", &HitLook::down, 0.0f, 10.0f, "%.1f deg"},
        {"Peak", "Punch peaks after", &HitLook::peak, 0.02f, 0.3f, "%.2f s"},
        {"Vignette", "Vignette darkness", &HitLook::vignette, 0.0f, 2.0f, "%.2f"},
        {"Reach", "Vignette reach", &HitLook::reach, 0.1f, 0.9f, "%.2f of the way in"},
        {"VignetteGone", "Vignette gone by", &HitLook::vignetteGone, 0.6f, 8.0f, "%.1f s"},
        {"Dim", "Whole view darkness", &HitLook::dim, 0.0f, 1.0f, "%.2f"},
        {"DimGone", "Whole view gone by", &HitLook::dimGone, 0.3f, 4.0f, "%.1f s"},
        {"Apart", "Head: double image apart", &HitLook::apart, 0.0f, 150.0f, "%.0f px at 1080p"},
        {"DoubleGone", "Head: double image gone by", &HitLook::doubleGone, 0.5f, 15.0f, "%.1f s"},
    };
    HitLook g_hit;

    // Moving's section in the file, and its values.
    constexpr const char* kMoving = "Moving";
    constexpr Parameter<MovingLook> kMovingParameters[] = {
        {"StanceSway", "Stance sway", &MovingLook::stanceSway, 0.0f, 2.0f, "%.2fx"},
    };
    MovingLook g_moving;

    // Health in the picture's section in the file, and its values.
    constexpr const char* kHealth = "Health in the picture";
    constexpr Parameter<HealthLook> kHealthParameters[] = {
        {"Colour3", "3 bars: colour", &HealthLook::colour3, 0.0f, 1.0f, "%.2f"},
        {"Colour2", "2 bars: colour", &HealthLook::colour2, 0.0f, 1.0f, "%.2f"},
        {"Grain2", "2 bars: grain", &HealthLook::grain2, 0.0f, 0.5f, "%.3f"},
        {"Glow2", "2 bars: glow", &HealthLook::glow2, 0.0f, 1.0f, "%.2f"},
        {"Colour1", "Last bar: colour", &HealthLook::colour1, 0.0f, 1.0f, "%.2f"},
        {"Grain1", "Last bar: grain", &HealthLook::grain1, 0.0f, 0.5f, "%.3f"},
        {"Glow1", "Last bar: glow", &HealthLook::glow1, 0.0f, 1.0f, "%.2f"},
        {"Fade", "Fades from one to the next over", &HealthLook::fade, 0.1f, 5.0f, "%.1f s"},
    };
    HealthLook g_health;

    constexpr Parameter<Values> kParameters[] = {
        {"HipCloser", "Closer##hip", &Values::hipCloser, -0.2f, 0.2f, "%.3f m", "At the hip"},
        {"HipUp", "Up##hip", &Values::hipUp, -0.1f, 0.1f, "%.3f m"},
        {"IronsCloser", "Closer##irons", &Values::ironsCloser, -0.3f, 0.3f, "%.3f m", "Down the irons"},
        {"IronsUp", "Up##irons", &Values::ironsUp, -0.01f, 0.01f, "%.4f m"},
        {"HoloCloser", "Closer##holo", &Values::holoCloser, -0.1f, 0.1f, "%.3f m",
         "Down the holo, on the irons'"},
        {"HoloUp", "Up##holo", &Values::holoUp, -0.01f, 0.01f, "%.4f m"},
        {"ScopeCloser", "Closer##scope", &Values::scopeCloser, -0.1f, 0.1f, "%.3f m",
         "Down the scope, from its eye relief"},
        {"KickPerImpulse", "Single shot kick", &Values::kickPerImpulse, 0.0f, 0.6f,
         "%.3f deg per N s", "Shot and recoil"},
        {"KickTime", "Single shot time", &Values::kickTime, 0.05f, 1.0f, "%.2f s"},
        {"KickDelay", "Single shot delay", &Values::kickDelay, 0.0f, 0.3f, "%.3f s"},
        {"KickBack", "Single shot kickback", &Values::kickBack, 0.0f, 0.1f, "%.3f m"},
        {"KickWiden", "Single shot view widening", &Values::kickWiden, 0.0f, 6.0f, "%.1f %%"},
        {"KickReturn", "Kickback comeback", &Values::kickReturn, 0.05f, 1.5f, "%.2f s"},
        {"RollPerImpulse", "Full auto roll", &Values::rollPerImpulse, 0.0f, 0.6f,
         "%.3f deg per N s"},
        {"RollCycle", "Full auto roll cycle", &Values::rollCycle, 0.04f, 2.0f, "%.2f s"},
        {"RollFade", "Kick to roll fade", &Values::rollFade, 0.0f, 2.0f, "%.2f s"},
        {"Shake", "Full auto shake and spread", &Values::shake, 0.0f, 10.0f, "%.1fx the kick"},
        {"PullBack", "Full auto pull-back", &Values::pullBack, 0.0f, 0.1f, "%.3f m"},
        {"FovKick", "Full auto view widening", &Values::fovKick, 0.0f, 5.0f, "%.1f %% a round"},
    };

    // The rifles', submachine guns' and machine guns' values until the file gives them their own,
    // and the shotguns'; every other weapon starts from Values' own.
    constexpr Values kLongGun = {0.07f, 0.1f, 0.102f, 0.133f, 0.08f, 0.11f};
    constexpr Values kShotgun = {0.201f, 0.15f, 0.1f, 0.103f, 0.08f, 0.11f};

    // A full-auto gun's values: `base` with its shake and pull-back, which go as the round's push
    // over the gun's loaded weight in data\fragments.py, and its widening, as the push alone, each
    // twice that held in one hand, against the AK-47's; the shake is in times the game's own kick,
    // which the game sizes differently per gun.
    constexpr Values FullAuto(Values base, float shake, float pullBack, float fovKick) {
        base.shake = shake;
        base.pullBack = pullBack;
        base.fovKick = fovKick;
        return base;
    }

    // A gun's place, in metres from the game's hold: closer and up at the hip and down the irons,
    // closer and up down a holo on top of the irons', and closer behind a scope.
    struct Place {
        float hipCloser = 0.0f;
        float hipUp = 0.0f;
        float ironsCloser = 0.0f;
        float ironsUp = 0.0f;
        float holoCloser = 0.0f;
        float holoUp = 0.0f;
        float scopeCloser = 0.0f;
    };

    // A gun's values: `base` with its place.
    constexpr Values Placed(Values base, const Place& place) {
        base.hipCloser = place.hipCloser;
        base.hipUp = place.hipUp;
        base.ironsCloser = place.ironsCloser;
        base.ironsUp = place.ironsUp;
        base.holoCloser = place.holoCloser;
        base.holoUp = place.holoUp;
        base.scopeCloser = place.scopeCloser;
        return base;
    }

    // A single-shot gun's values: `base` with how far a shot knocks it back, widens the view and
    // takes to come back, as a spring struck by the round's push: back as the push over the root of
    // the gun's weight, the view as the push alone, both against the AK-47's, and slower back the
    // harder the push.
    constexpr Values SingleShot(Values base, float kickBack, float kickWiden, float kickReturn) {
        base.kickBack = kickBack;
        base.kickWiden = kickWiden;
        base.kickReturn = kickReturn;
        return base;
    }

    // A weapon the window lists: its section in the file, its archetype under weapons or
    // DLC1Weapons, which its variants are named under too, its values until the file gives it its
    // own, whether it is held in one hand, and whether that hand is the right at the side of the view.
    struct Weapon {
        const char* name;
        const char* archetype;
        Values defaults;
        bool oneHanded = false;
        bool atTheSide = false;
    };

    constexpr Weapon kWeapons[] = {
        {"Makarov", "Secondary.Makarov", SingleShot(Values{}, 0.016f, 0.5f, 0.27f), false, true},
        {"6P9", "Secondary.SilencedMakarov_6P9", SingleShot(Values{}, 0.012f, 0.5f, 0.26f), false,
         true},
        {"Star .45", "Secondary.Star45", SingleShot(Values{}, 0.027f, 1.0f, 0.33f), false, true},
        {"Eagle .50", "Secondary.DesertEagle", SingleShot(Values{}, 0.042f, 2.4f, 0.52f), false,
         true},
        {"MAC-10", "Secondary.MAC10", Placed(FullAuto(kLongGun, 8.8f, 0.064f, 2.1f), {.ironsCloser = 0.008f, .ironsUp = 0.0007f}), true, true},
        {"Uzi", "Secondary.Uzi", Placed(FullAuto(kLongGun, 3.5f, 0.04f, 1.6f), {.ironsCloser = -0.056f}), true, true},
        {"MP5", "Primary.MP5",
         Placed(FullAuto(kLongGun, 2.4f, 0.021f, 0.8f), {.hipCloser = -0.004f, .hipUp = -0.01f, .ironsCloser = 0.058f, .ironsUp = 0.0008f, .holoCloser = 0.1f})},
        {"AK-47", "Primary.AK47",
         Placed(FullAuto(kLongGun, 1.5f, 0.03f, 1.5f), {.hipCloser = 0.012f, .ironsCloser = 0.066f, .holoCloser = -0.02f})},
        {"FAL", "Primary.FNFAL",
         Placed(FullAuto(kLongGun, 1.7f, 0.037f, 2.0f), {.hipCloser = 0.014f, .ironsCloser = -0.035f, .ironsUp = 0.0003f})},
        {"G3", "Primary.G3KA4",
         Placed(FullAuto(kLongGun, 2.4f, 0.033f, 1.7f), {.hipCloser = -0.057f, .hipUp = -0.025f, .holoCloser = 0.1f})},
        {"AR-16", "Primary.M16",
         Placed(FullAuto(kLongGun, 2.0f, 0.022f, 1.0f), {.ironsCloser = -0.031f, .ironsUp = 0.0004f, .holoCloser = 0.083f})},
        {"Homeland 37", "Primary.Ithaca",
         Placed(SingleShot(kShotgun, 0.044f, 2.9f, 0.64f), {.ironsCloser = -0.063f})},
        {"SPAS-12", "Primary.SPAS12",
         Placed(SingleShot(kShotgun, 0.04f, 2.9f, 0.64f), {.hipCloser = 0.033f, .hipUp = 0.027f, .ironsCloser = 0.194f})},
        {"USAS-12", "Primary.USAS12",
         Placed(FullAuto(kShotgun, 0.8f, 0.041f, 2.9f), {.hipCloser = -0.031f, .ironsCloser = 0.044f})},
        {"Sawed-off shotgun", "DLC1.SawedOffShotgun", SingleShot(kShotgun, 0.039f, 2.6f, 0.59f)},
        {"Silenced shotgun", "DLC1.SilencedShotgun", SingleShot(kShotgun, 0.038f, 2.5f, 0.56f)},
        {"Dart Rifle", "Special.Dart_Rifle", kLongGun},
        {"M1903", "Special.M1903",
         Placed(SingleShot(kLongGun, 0.028f, 2.1f, 0.49f), {.hipCloser = -0.023f, .hipUp = 0.013f, .ironsCloser = 0.14f})},
        {"Dragunov", "Primary.Dragunov",
         Placed(SingleShot(kLongGun, 0.026f, 2.0f, 0.48f), {.hipCloser = 0.06f, .ironsCloser = 0.3f})},
        {"AS50", "Primary.AS50", SingleShot(kLongGun, 0.056f, 4.8f, 1.0f)},
        {"M249", "Special.M249_Saw", FullAuto(kLongGun, 0.3f, 0.008f, 1.0f)},
        {"PKM", "Special.PKM", Placed(FullAuto(kLongGun, 0.6f, 0.02f, 2.0f), {.ironsCloser = 0.175f})},
        {"M79", "Secondary.M79"},
        {"MGL-140", "Primary.MGL140"},
        {"RPG-7", "Special.RPG7"},
        {"Carl Gustaf", "Special.Carl_Gustaf"},
        {"Crossbow", "DLC1.Crossbow"},
        {"LPO-50", "Special.LPO50"},
        {"Flare gun", "Special.Flare_Gun"},
        {"Mortar", "Special.Mortar"},
        {"Machete", "HandToHand"},
    };

    // A set for each weapon in kWeapons, in its order, then one for the weapons it leaves out.
    constexpr size_t kOther = std::size(kWeapons);
    std::array<Values, kOther + 1> g_weapons;
    // The weapon in hand's set; the set the sliders edit, and the set in hand they last followed.
    std::atomic<size_t> g_inHand{kOther};
    size_t g_edited = kOther;
    size_t g_followed = kOther;
    // Whether a slider has moved since the file was last written.
    bool g_unsaved = false;
    std::atomic<int> g_swayRequest{-1};
    std::atomic<bool> g_idleInspection{true};

    const char* NameOf(size_t weapon) {
        return weapon < kOther ? kWeapons[weapon].name : "Other weapons";
    }

    size_t IndexOf(std::string_view entity) {
        const size_t root = entity.find('.');
        const std::string_view archetype =
            root == std::string_view::npos ? std::string_view{} : entity.substr(root + 1);
        for (size_t weapon = 0; weapon < kOther; ++weapon) {
            const std::string_view listed = kWeapons[weapon].archetype;
            if (archetype.starts_with(listed) &&
                (archetype.size() == listed.size() || archetype[listed.size()] == '.')) {
                return weapon;
            }
        }
        return kOther;
    }

    // Beside fcse.ini, in the folder the game was started from.
    const std::filesystem::path& File() {
        static const std::filesystem::path file = [] {
            std::wstring exe(32768, L'\0');
            exe.resize(GetModuleFileNameW(nullptr, exe.data(), static_cast<DWORD>(exe.size())));
            return std::filesystem::path(exe).parent_path() / L"aiming-overhaul.ini";
        }();
        return file;
    }

    std::string_view Trim(std::string_view text) {
        const size_t first = text.find_first_not_of(" \t\r");
        return first == std::string_view::npos
                   ? std::string_view{}
                   : text.substr(first, text.find_last_not_of(" \t\r") - first + 1);
    }

    template <class T, size_t N>
    void WriteSection(std::ofstream& file, const char* name, const Parameter<T> (&parameters)[N],
                      const T& values) {
        file << "\n[" << name << "]\n";
        for (const Parameter<T>& parameter : parameters) {
            char value[32];
            const char* end =
                std::to_chars(value, value + sizeof(value), values.*parameter.member).ptr;
            file << parameter.key << " = " << std::string_view(value, end - value) << "\n";
        }
    }

    // Sets the value `key` names to `number`, where it is one of these and a number.
    template <class T, size_t N>
    void Read(std::string_view key, std::string_view number, const Parameter<T> (&parameters)[N],
              T& values) {
        const auto parameter = std::find_if(std::begin(parameters), std::end(parameters),
                                            [&](const Parameter<T>& p) { return key == p.key; });
        float read = 0.0f;
        if (parameter != std::end(parameters) &&
            std::from_chars(number.data(), number.data() + number.size(), read).ec == std::errc{}) {
            values.*parameter->member = std::clamp(read, parameter->min, parameter->max);
        }
    }

    // True when a slider moved.
    template <class T, size_t N>
    bool DrawSliders(const Parameter<T> (&parameters)[N], T& values) {
        bool moved = false;
        for (const Parameter<T>& parameter : parameters) {
            if (parameter.heading != nullptr) {
                ImGui::SeparatorText(parameter.heading);
            }
            moved |= ImGui::SliderFloat(parameter.label, &(values.*parameter.member), parameter.min,
                                        parameter.max, parameter.format,
                                        ImGuiSliderFlags_AlwaysClamp);
        }
        return moved;
    }

    // A section every weapon shares: its name, and its values read from a line and written out.
    struct Section {
        const char* name;
        void (*read)(std::string_view key, std::string_view number);
        void (*write)(std::ofstream& file, const char* name);
    };

    template <const auto& parameters, auto& values>
    constexpr Section Shared(const char* name) {
        return {name,
                [](std::string_view key, std::string_view number) {
                    Read(key, number, parameters, values);
                },
                [](std::ofstream& file, const char* name) {
                    WriteSection(file, name, parameters, values);
                }};
    }

    const Section kShared[] = {
        Shared<kSightParameters, g_sights>(kSights),
        Shared<kDirtParameters, g_dirt>(kDirt),
        Shared<kHitParameters, g_hit>(kHit),
        Shared<kHealthParameters, g_health>(kHealth),
        Shared<kMovingParameters, g_moving>(kMoving),
    };

    void Save() {
        std::ofstream file(File(), std::ios::trunc);
        file << "; Aiming Overhaul, the sections every weapon shares, then one per weapon. Set in "
                "its window in\n; DevTools' overlay and read at launch.\n";
        for (const Section& section : kShared) {
            section.write(file, section.name);
        }
        for (size_t weapon = 0; weapon < g_weapons.size(); ++weapon) {
            WriteSection(file, NameOf(weapon), kParameters, g_weapons[weapon]);
        }
        file.close();
        if (!file) {
            FCSE::ApiPointer()->Log("tuning: aiming-overhaul.ini could not be written");
        }
    }
}

const SightsLook& AimingOverhaul::Tuning::Sights() {
    return g_sights;
}

const MovingLook& AimingOverhaul::Tuning::Moving() {
    return g_moving;
}

const DirtLook& AimingOverhaul::Tuning::DirtInTheEye() {
    return g_dirt;
}

const HitLook& AimingOverhaul::Tuning::BeingHit() {
    return g_hit;
}

const HealthLook& AimingOverhaul::Tuning::HealthPicture() {
    return g_health;
}

void AimingOverhaul::Tuning::Follow() {
    g_inHand = IndexOf(Aim::WeaponName());
}

const Values& AimingOverhaul::Tuning::InHand() {
    return g_weapons[g_inHand];
}

bool AimingOverhaul::Tuning::OneHanded() {
    const size_t weapon = g_inHand;
    return weapon < kOther && kWeapons[weapon].oneHanded;
}

bool AimingOverhaul::Tuning::AtTheSide() {
    const size_t weapon = g_inHand;
    return weapon < kOther && kWeapons[weapon].atTheSide;
}

void AimingOverhaul::Tuning::Load() {
    for (size_t weapon = 0; weapon < g_weapons.size(); ++weapon) {
        g_weapons[weapon] = weapon < kOther ? kWeapons[weapon].defaults : Values{};
    }
    // A line outside a known section changes nothing.
    std::ifstream file(File());
    const Section* shared = nullptr;
    Values* weapon = nullptr;
    std::string line;
    while (std::getline(file, line)) {
        const std::string_view text = Trim(line);
        if (text.starts_with('[') && text.ends_with(']')) {
            const std::string_view name = text.substr(1, text.size() - 2);
            const auto found = std::find_if(std::begin(kShared), std::end(kShared),
                                            [&](const Section& s) { return name == s.name; });
            shared = found != std::end(kShared) ? found : nullptr;
            weapon = nullptr;
            for (size_t i = 0; i < g_weapons.size() && weapon == nullptr; ++i) {
                if (name == NameOf(i)) {
                    weapon = &g_weapons[i];
                }
            }
            continue;
        }
        const size_t equals = text.find('=');
        if (equals == std::string_view::npos) {
            continue;
        }
        const std::string_view key = Trim(text.substr(0, equals));
        const std::string_view number = Trim(text.substr(equals + 1));
        if (shared != nullptr) {
            shared->read(key, number);
        } else if (weapon != nullptr) {
            Read(key, number, kParameters, *weapon);
        }
    }
    Save();
}

int AimingOverhaul::Tuning::TakeSwayRequest() {
    return g_swayRequest.exchange(-1);
}

bool AimingOverhaul::Tuning::IdleInspection() {
    return g_idleInspection;
}

void AimingOverhaul::Tuning::DrawWindow(void*) {
    ImGui::SeparatorText("While setting up, for this session");
    bool sway = Sway::Enabled();
    if (ImGui::Checkbox("Sway", &sway)) {
        g_swayRequest = sway ? 1 : 0;
    }
    ImGui::SetItemTooltip("The Sway setting of the mod configuration menu, for this session.");
    bool idle = g_idleInspection;
    if (ImGui::Checkbox("Idle inspection", &idle)) {
        g_idleInspection = idle;
    }
    ImGui::SetItemTooltip("Whether the player looks over the gun when left standing; off holds the "
                          "gun still.");

    ImGui::SeparatorText("Down the sights, every weapon");
    ImGui::SetItemTooltip("Sway left down the sights, standing and crouched, how much narrower the "
                          "view is down every sight than at the hip, the seconds a scope's "
                          "surroundings take to blur, how much a held scope lags the look, and focusing down the iron sights.");
    g_unsaved |= DrawSliders(kSightParameters, g_sights);

    ImGui::SeparatorText("Moving, every weapon");
    ImGui::SetItemTooltip("How much the gun dips with each step and with a crouch or a stand.");
    g_unsaved |= DrawSliders(kMovingParameters, g_moving);

    ImGui::SeparatorText("Dirt in the eye, every weapon");
    g_unsaved |= DrawSliders(kDirtParameters, g_dirt);
    if (ImGui::Button("Throw dirt")) {
        Dirt::Throw();
    }
    ImGui::SetItemTooltip("Throws dirt in the eye as a round landing a metre to the right would.");

    ImGui::SeparatorText("Being hit, every weapon");
    g_unsaved |= DrawSliders(kHitParameters, g_hit);
    if (ImGui::Button("Hit the body")) {
        Hit::Try(Hit::Where::kBody);
    }
    ImGui::SameLine();
    if (ImGui::Button("Hit the head")) {
        Hit::Try(Hit::Where::kHead);
    }

    ImGui::SeparatorText("Health in the picture, every weapon");
    g_unsaved |= DrawSliders(kHealthParameters, g_health);
    ImGui::TextUnformatted("Show:");
    constexpr const char* kShown[] = {"Health", "3 bars", "2 bars", "Last bar"};
    for (int level = 0; level < static_cast<int>(std::size(kShown)); ++level) {
        ImGui::SameLine();
        if (ImGui::RadioButton(kShown[level], Health::Shown() == level)) {
            Health::Show(level);
        }
    }
    ImGui::SetItemTooltip("Shows a health level whatever the player's health, until Health is picked.");

    ImGui::SeparatorText("Each weapon");
    if (g_inHand != g_followed) {
        g_followed = g_inHand;
        g_edited = g_followed;
    }
    if (ImGui::BeginCombo("Weapon", NameOf(g_edited))) {
        for (size_t weapon = 0; weapon < g_weapons.size(); ++weapon) {
            if (ImGui::Selectable(NameOf(weapon), weapon == g_edited)) {
                g_edited = weapon;
            }
        }
        ImGui::EndCombo();
    }
    ImGui::SetItemTooltip("The weapon the values below are for: the one in hand when it changes, or "
                          "any picked here.");
    g_unsaved |= DrawSliders(kParameters, g_weapons[g_edited]);
    ShotShake::DrawLastShot();
    if (g_unsaved && !ImGui::IsAnyItemActive()) {
        Save();
        g_unsaved = false;
    }
}
