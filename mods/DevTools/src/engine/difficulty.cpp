#include "engine/difficulty.h"

#include "dunia/game.h"
#include "dunia/memory.h"

#include <cstdint>
#include <iterator>

namespace {
    constexpr ptrdiff_t kGameplayManagerDifficulty = 0x40;

    const char* const kNames[] = {"Easy", "Normal", "Hardcore", "Infamous"};
    constexpr char kUnknown[] = "difficulty unknown";
}

namespace DevTools::Difficulty {

const char* Name() {
    const uint32_t* id = Dunia::CFCXGameplayManager::ServiceId.get();
    const uint32_t* built = Dunia::CFCXGameplayManager::ServiceIdBuilt.get();
    if (id == nullptr || built == nullptr || *built == 0) {
        return kUnknown;
    }
    void* gameplay = Dunia::CGameModeManager::Service(id);
    if (gameplay == nullptr) {
        return kUnknown;
    }
    const auto level = Dunia::Field<uint32_t>(gameplay, kGameplayManagerDifficulty);
    return level < std::size(kNames) ? kNames[level] : kUnknown;
}

}
