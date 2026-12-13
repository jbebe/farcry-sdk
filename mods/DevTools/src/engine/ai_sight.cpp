#include "engine/ai_sight.h"

#include "dunia/ai.h"
#include "dunia/memory.h"
#include "fcse_api.h"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <mutex>
#include <unordered_map>

namespace {
    using Dunia::Field;
    namespace CPawnAgent = Dunia::CPawnAgent;
    namespace CSensorySystemKBEntry = Dunia::CSensorySystemKBEntry;
    namespace CVisibilityContext = Dunia::CVisibilityContext;
    namespace SPawnFOVPerRegion = Dunia::SPawnFOVPerRegion;
    using DevTools::AiSight::Point;
    using DevTools::AiSight::Sight;
    using Clock = std::chrono::steady_clock;

    // __thiscall methods, which free functions spell __fastcall with an unused edx.
    using AddTargetDataFn = void(__fastcall*)(void* senses, void* unused, const uint8_t* target,
                                              const uint8_t* context);

    // CSensorySystem::AddTargetDataToKB.
    FCSE::Relocation<AddTargetDataFn> g_addTargetData{FCSE::Uplay(0x00A03120)};
    AddTargetDataFn g_originalAddTargetData = nullptr;

    // The visual target's AI object, whose id keys the knowledge base, and its agent.
    constexpr ptrdiff_t kTargetObject = 0x04;
    constexpr ptrdiff_t kObjectId = 0x0C;
    constexpr ptrdiff_t kTargetAgent = 0x08;
    // SPawnFOVPerRegion: the focus cone's angle as authored, before the engine adjusts it.
    constexpr ptrdiff_t kBaseFocusAngle = 0x14;
    // CSensorySystemKBEntry flags: bits 0 to 2 set when inside both cones.
    constexpr uint32_t kPlainlySeen = 0x7;

    // A soldier whose vision has not updated for this long is dead, gone, or too far to matter, and
    // nothing is copied once nobody has asked for this long.
    constexpr auto kStale = std::chrono::seconds(1);

    struct Copy {
        Sight sight;
        Clock::time_point at;
    };

    std::atomic<Clock::rep> g_askedUntil{0};
    std::mutex g_mutex;
    std::unordered_map<const void*, Copy> g_sights;

    void Capture(void* senses, const uint8_t* target, const uint8_t* context, Clock::time_point now) {
        Sight sight = {};
        const void* observer = Field<const void*>(context, CVisibilityContext::kObserver);
        CPawnAgent::GetPosition(observer, reinterpret_cast<float(&)[3]>(sight.feet));
        sight.eye = Field<Point>(context, CVisibilityContext::kEye);
        sight.view = Field<Point>(context, CVisibilityContext::kView);
        sight.target = Field<Point>(context, CVisibilityContext::kTargetPosition);
        const auto* cones = Field<const uint8_t*>(context, CVisibilityContext::kCones);
        sight.focusLength = Field<float>(cones, SPawnFOVPerRegion::kFocusLength);
        sight.baseFocusAngle = Field<float>(cones, kBaseFocusAngle);
        sight.peripheralLength = Field<float>(cones, SPawnFOVPerRegion::kPeripheralLength);
        sight.peripheralAngle = Field<float>(cones, SPawnFOVPerRegion::kPeripheralAngle);
        sight.fuzzy = Field<float>(observer, CPawnAgent::kFuzzyVisibility);
        sight.clear = Field<float>(observer, CPawnAgent::kClearVisibility);

        const uint32_t id = Field<uint32_t>(Field<const void*>(target, kTargetObject), kObjectId);
        uint8_t* entry = nullptr;
        void* knowledge = Field<void*>(senses, Dunia::CSensorySystem::kKnowledge);
        sight.known = Dunia::CSensorySystemKB::GetKBEntryForEntity(knowledge, nullptr, &id, &entry) &&
                      entry != nullptr;
        if (sight.known) {
            sight.visibility = Field<float>(entry, CSensorySystemKBEntry::kVisibility);
            sight.plainlySeen = (Field<uint32_t>(entry, CSensorySystemKBEntry::kFlags) & kPlainlySeen) == kPlainlySeen;
            sight.believed = Field<Point>(entry, CSensorySystemKBEntry::kPosition);
        }

        const std::lock_guard lock(g_mutex);
        g_sights[observer] = {sight, now};
    }

    void __fastcall AddTargetDataDetour(void* senses, void* unused, const uint8_t* target,
                                        const uint8_t* context) {
        g_originalAddTargetData(senses, unused, target, context);
        const auto now = Clock::now();
        if (now.time_since_epoch().count() >= g_askedUntil.load(std::memory_order_relaxed)) {
            return;
        }
        const void* agent = Field<const void*>(target, kTargetAgent);
        if (agent != nullptr && CPawnAgent::IsAPlayer(agent)) {
            Capture(senses, target, context, now);
        }
    }
}

namespace DevTools::AiSight {

void Snapshot(std::vector<Sight>& out) {
    out.clear();
    const auto now = Clock::now();
    g_askedUntil.store((now + kStale).time_since_epoch().count(), std::memory_order_relaxed);
    const std::lock_guard lock(g_mutex);
    std::erase_if(g_sights, [now](const auto& entry) { return now - entry.second.at > kStale; });
    for (const auto& [observer, copy] : g_sights) {
        out.push_back(copy.sight);
    }
}

void Install() {
    if (!g_addTargetData || !Dunia::CSensorySystemKB::GetKBEntryForEntity ||
        !FCSE::ApiPointer()->Hook(reinterpret_cast<void*>(g_addTargetData.address()),
                                  reinterpret_cast<void*>(&AddTargetDataDetour),
                                  reinterpret_cast<void**>(&g_originalAddTargetData))) {
        FCSE::ApiPointer()->Log("ai sight: the soldiers' vision update was not found in this build");
    }
}

}
