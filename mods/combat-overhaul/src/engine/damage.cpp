// Damage stims and the counters components they hit: the fields and handlers every damage feature
// reads.
#include "engine/damage.h"

#include "engine/game.h"
#include "engine/memory.h"

#include <cmath>

namespace {
    using namespace CombatOverhaul::Damage;

    // CEntityEventStims.
    constexpr ptrdiff_t kStimSender = 0x3C;
    constexpr ptrdiff_t kStimInstigator = 0x40;
    constexpr ptrdiff_t kStimDetail = 0x44;
    constexpr ptrdiff_t kStimType = 0x48;
    constexpr uint32_t kBulletImpact = FCSE::Crc32("BulletImpact");
    constexpr ptrdiff_t kStimBodyParts = 0x5C;

    // CFCXCountersComponent and its health CCounter.
    constexpr ptrdiff_t kCountersHealth = 0x44;
    constexpr ptrdiff_t kCounterValue = 0x10;

    // In the order CFCXCountersService::ApplyLocationMultiplier tests the bits.
    constexpr struct {
        uint32_t mask;
        BodyPart part;
    } kPartBits[] = {{0x003, kTorso}, {0x040, kHead}, {0x028, kHands},
                     {0x500, kFeet},  {0x014, kArms}, {0x280, kLegs}};
}

namespace CombatOverhaul::Damage {

FCSE::Relocation<StimHandlerFn> SoldierDamage{FCSE::Uplay(0x0069C9C0)};

int Type(const uint8_t* stim) { return Read<int>(stim, kStimType); }

BodyPart Part(const uint8_t* stim) {
    const auto parts = Read<uint32_t>(stim, kStimBodyParts);
    for (const auto& bit : kPartBits) {
        if (parts & bit.mask) {
            return bit.part;
        }
    }
    return kNoBodyPart;
}

bool FromGun(const uint8_t* stim) { return Read<uint32_t>(stim, kStimDetail) == kBulletImpact; }

bool ByPlayer(const uint8_t* stim) {
    return Game::IsPlayerEntity(Game::ProxyEntity(Read<const void*>(stim, kStimInstigator)));
}

bool SentByPlayer(const uint8_t* stim) {
    return Game::IsPlayerEntity(Game::ProxyEntity(Read<const void*>(stim, kStimSender)));
}

float Health(const void* counters) {
    const auto* counter = Read<const void*>(counters, kCountersHealth);
    return counter != nullptr ? Read<float>(counter, kCounterValue) : NAN;
}

}
