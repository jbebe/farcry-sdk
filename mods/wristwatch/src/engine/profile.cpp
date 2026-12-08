// The cheat flags the game profile carries.
#include "engine/profile.h"

#include "engine/memory.h"
#include "fcse_api.h"

namespace {
    using Wristwatch::Field;

    // The pointer is read out of the MOV EAX,[imm32] that opens CWeaponBazaar::IsWeaponUnlocked.
    FCSE::Relocation<uint8_t*> g_profileLoad{FCSE::Pattern("A1 ?? ?? ?? ?? 83 B8 A0 00 00 00 00")};

    constexpr size_t kProfileOperand = 1;
    constexpr ptrdiff_t kIgnorePlayer = 0xD0;
    constexpr ptrdiff_t kGodMode = 0x94;

    uint8_t* const* g_profile = nullptr;

    uint8_t* Current() { return g_profile != nullptr ? *g_profile : nullptr; }

    int32_t Read(ptrdiff_t offset) {
        uint8_t* profile = Current();
        return profile != nullptr ? Field<int32_t>(profile, offset) : 0;
    }

    void Write(ptrdiff_t offset, int32_t value) {
        if (uint8_t* profile = Current()) {
            Field<int32_t>(profile, offset) = value;
        }
    }
}

namespace Wristwatch::Profile {

bool Install() {
    if (!g_profileLoad) {
        FCSE::ApiPointer()->Log("profile: the game profile pointer was not found in this build");
        return false;
    }
    g_profile = *reinterpret_cast<uint8_t* const* const*>(g_profileLoad.get() + kProfileOperand);
    return true;
}

bool Ready() { return Current() != nullptr; }

int32_t IgnorePlayer() { return Read(kIgnorePlayer); }

void SetIgnorePlayer(int32_t value) { Write(kIgnorePlayer, value); }

int32_t GodMode() { return Read(kGodMode); }

void SetGodMode(int32_t value) { Write(kGodMode, value); }

}
