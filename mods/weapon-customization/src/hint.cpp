// The selector's hint. See hint.h.
#include "hint.h"

#include "dunia/game.h"
#include "dunia/lua.h"
#include "fcse_api.h"
#include "gun_types.h"
#include "setup.h"

#include <string>

namespace {
    constexpr char kChunk[] = "weapon-customization";

    // The type the hint up now was made for, or null when none is up.
    const WeaponCustomization::GunTypes::GunType* g_shownFor = nullptr;

    void Run(const std::string& code) {
        void* scripts = Dunia::GetScriptSystem();
        if (scripts == nullptr ||
            !Dunia::CScriptSystem::ExecuteBuffer(scripts, nullptr, code.c_str(), code.size(), kChunk)) {
            FCSE::Logf("hint: the script engine refused a chunk");
        }
    }

    // The Tutorial string naming the keys `type` takes, WC_KEYS_ and the keys' digits; empty for none.
    std::string IdFor(const WeaponCustomization::GunTypes::GunType& type) {
        using namespace WeaponCustomization::Setup;
        const int offered = Keys(type);
        std::string keys;
        for (int key = 0; key < 3; ++key) {
            if (offered >> key & 1) {
                keys += static_cast<char>('1' + key);
            }
        }
        return keys.empty() ? keys : "WC_KEYS_" + keys;
    }
}

namespace WeaponCustomization::Hint {

void Follow(bool open) {
    const GunTypes::GunType* type = open ? Setup::Type() : nullptr;
    if (type == g_shownFor) {
        return;
    }
    if (g_shownFor != nullptr) {
        Run("if WCHint then CGameMessageBoxHelper_GetInstance():HideFloatingTutorialMessageBox(WCHint); WCHint=nil end");
    }
    // A hint of the game's own, a tutorial's, stays: the game shows one at a time.
    const bool gameHint = type != nullptr && Dunia::CGameMessageBoxHelper::FloatingShown();
    const std::string id = type != nullptr && !gameHint ? IdFor(*type) : std::string();
    if (!id.empty()) {
        Run("WCHintSink=WCHintSink or {E=function() end}; WCHint="
            "CGameMessageBoxHelper_GetInstance():CreateFloatingTutorialMessageBox(\"" +
            id + "\", WCHintSink, \"E\")");
    }
    g_shownFor = type;
}

}
