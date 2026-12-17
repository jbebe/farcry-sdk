// Raising and lowering the stock Watch gadget through the game's own inventory and state machine.
#include "raise.h"

#include "engine/entity.h"
#include "engine/lua.h"
#include "engine/memory.h"
#include "engine/player.h"
#include "fcse_api.h"

#include <algorithm>
#include <atomic>
#include <cstring>

namespace {
    using Wristwatch::Field;
    namespace Player = Wristwatch::Player;
    namespace Entity = Wristwatch::Entity;

    using ViewFn = void(__fastcall*)(uint8_t* view);
    using LockedFn = bool(__fastcall*)(uint8_t* view);
    using SelectFn = bool(__fastcall*)(uint8_t* view, void* unused, const uint32_t* category);
    using WielderFn = void*(__fastcall*)(uint8_t* gadget);
    using EquipFn = void(__fastcall*)(uint8_t* strategy, void* unused);
    using EventFn = bool(__fastcall*)(uint8_t* strategy, void* unused, const uint8_t* event);

    FCSE::Relocation<LockedFn> g_isLocked{FCSE::Uplay(0x001260E0)};
    FCSE::Relocation<ViewFn> g_backup{FCSE::Uplay(0x00129F40)};
    FCSE::Relocation<ViewFn> g_unlock{FCSE::Uplay(0x001260D0)};
    FCSE::Relocation<ViewFn> g_lock{FCSE::Uplay(0x001260C0)};
    FCSE::Relocation<ViewFn> g_restore{FCSE::Uplay(0x0012B3A0)};
    FCSE::Relocation<SelectFn> g_select{FCSE::Uplay(0x0012E400)};
    // CEquipmentBase::GetWielder: the pawn holding the gadget, which is its strategy's +0x38.
    FCSE::Relocation<WielderFn> g_getWielder{FCSE::Uplay(0x00156BA0)};
    // CGadgetUseWatchStrategy's OnEquip, and its OnEvent: __thiscall with the event as its one stack argument.
    FCSE::Relocation<EquipFn> g_equipSite{FCSE::Uplay(0x0072DE70)};
    FCSE::Relocation<EventFn> g_eventSite{FCSE::Uplay(0x0072E090)};
    EquipFn g_equip = nullptr;
    EventFn g_event = nullptr;

    constexpr uint32_t kWatch = FCSE::Crc32("watch");
    constexpr uint32_t kSwitch = FCSE::Crc32("switch");
    constexpr uint32_t kSkipSleep = FCSE::Crc32("skip_sleep");
    constexpr uint32_t kUseGadget = FCSE::Crc32("usegadget");
    constexpr uint32_t kQuickSave = FCSE::Crc32("quicksave");
    constexpr uint32_t kPauseMenu = FCSE::Crc32("show_pausemenu");
    // A signal no listener knows, which `usegadget` becomes while our raise is up.
    constexpr uint32_t kTaken = FCSE::Crc32("Wristwatch.Taken");
    constexpr char kPopDialMap[] = "PopPlayerActionMap(\"watch\")";

    // The strategy's gadget, the bedroll's id, the dial's angle and its offset ahead of now, and the mode that has
    // the dial's action map pushed.
    constexpr ptrdiff_t kStrategyGadget = 0x38;
    constexpr ptrdiff_t kStrategyBedroll = 0x50;
    constexpr ptrdiff_t kStrategyDialAngle = 0x6C;
    constexpr ptrdiff_t kStrategyDialOffset = 0x74;
    constexpr ptrdiff_t kStrategyControlMode = 0x80;
    constexpr uint32_t kNoId = 0xFFFFFFFFu;
    // The gadget's handle of its entity.
    constexpr ptrdiff_t kGadgetHandle = 0x08;
    // An event's name, a game std::string: its inline text or pointer, its size and its capacity.
    constexpr ptrdiff_t kEventName = 0x0C;
    constexpr ptrdiff_t kEventNameSize = 0x1C;
    constexpr ptrdiff_t kEventNameCapacity = 0x20;
    constexpr uint32_t kInlineCapacity = 16;

    // Seconds the watch has to come up after the select, and between a lowering's signals.
    constexpr float kRaiseWait = 5.0f;
    constexpr float kLowerWait = 0.25f;

    bool g_enabled = false;
    bool g_wantDial = false;
    // The watch strategy while it is wielded, and whether we raised it.
    std::atomic<uint8_t*> g_strategy{nullptr};
    std::atomic<bool> g_ours{false};
    std::atomic<bool> g_confirm{false};
    // On the game thread: a raise started and not yet up, its inventory view, and what to put back of it.
    bool g_pending = false;
    uint8_t* g_view = nullptr;
    bool g_wasLocked = false;
    bool g_backedUp = false;
    float g_wait = 0.0f;
    // Seconds to the next lowering signal, negative while not lowering.
    float g_lowerIn = -1.0f;
    // Whether this raise has the dial's action map pushed, kept because the stock unequip clears the control mode.
    bool g_hasDialMap = false;

    bool NamedEvent(const uint8_t* event, const char* name) {
        uint8_t* object = const_cast<uint8_t*>(event);
        const uint32_t size = Field<uint32_t>(object, kEventNameSize);
        const char* text = Field<uint32_t>(object, kEventNameCapacity) < kInlineCapacity
                               ? reinterpret_cast<const char*>(object + kEventName)
                               : Field<const char*>(object, kEventName);
        return size == std::strlen(name) && std::memcmp(text, name, size) == 0;
    }

    void Hide(uint8_t* gadget) {
        uint8_t* entity = Entity::OfHandle(Field<uint8_t*>(gadget, kGadgetHandle));
        if (entity != nullptr) {
            Entity::SetVisible(entity, false);
        }
    }

    void __fastcall OnEquip(uint8_t* strategy, void* unused) {
        // Whether this raise is ours rather than a bed's.
        const bool started = g_pending;
        const bool ours = started || Field<int32_t>(strategy, kStrategyControlMode) != 1;
        g_pending = false;
        // The inventory, locked while our watch comes up, opens to the game's own switch once it is up.
        if (started && !g_wasLocked) {
            g_unlock(g_view);
        }
        if (ours && g_wantDial) {
            Field<int32_t>(strategy, kStrategyControlMode) = 1;
            Field<uint32_t>(strategy, kStrategyBedroll) = kNoId;
            Field<uint32_t>(strategy, kStrategyBedroll + 4) = kNoId;
        }
        g_ours = ours;
        g_strategy = strategy;
        g_equip(strategy, unused);
        g_hasDialMap = Field<int32_t>(strategy, kStrategyControlMode) == 1;
        if (uint8_t* gadget = Field<uint8_t*>(strategy, kStrategyGadget)) {
            Hide(gadget);
        }
    }

    bool __fastcall OnEvent(uint8_t* strategy, void* unused, const uint8_t* event) {
        if (g_ours && strategy == g_strategy && (NamedEvent(event, "use") || NamedEvent(event, "WakeUp"))) {
            return true;
        }
        return g_event(strategy, unused, event);
    }

    // Puts the inventory back as it was before our raise.
    void PutBack(uint8_t* pawn) {
        uint8_t* view = Player::InventoryView(pawn);
        g_unlock(view);
        if (g_backedUp) {
            g_restore(view);
        }
        if (g_wasLocked) {
            g_lock(view);
        }
        g_backedUp = false;
        g_wasLocked = false;
    }

    void Clear() {
        // The stock unequip pops the dial's map only from the top of the action stack.
        if (g_hasDialMap) {
            Wristwatch::Lua::Run(kPopDialMap);
        }
        g_strategy = nullptr;
        g_ours = false;
        g_pending = false;
        g_view = nullptr;
        g_backedUp = false;
        g_wasLocked = false;
        g_wait = 0.0f;
        g_lowerIn = -1.0f;
        g_hasDialMap = false;
    }

    // Where the watch cannot be up: at the wheel, swimming, or with the camera taken.
    bool Blocked(uint8_t* pawn) {
        return Player::InVehicle(pawn) || Player::Swimming(pawn) || Player::CameraLocked();
    }

    bool Allowed(uint8_t* pawn) { return Player::Alive(pawn) && !Blocked(pawn); }

    void Start(uint8_t* pawn) {
        uint8_t* view = Player::InventoryView(pawn);
        g_wasLocked = g_isLocked(view);
        if (g_wasLocked) {
            g_unlock(view);
        } else {
            g_backup(view);
            g_backedUp = true;
        }
        uint32_t category = kWatch;
        g_pending = true;
        g_view = view;
        g_wait = kRaiseWait;
        if (!g_select(view, nullptr, &category)) {
            PutBack(pawn);
            Clear();
            return;
        }
        Player::Signal(pawn, kSwitch);
        g_lock(view);
    }
}

namespace Wristwatch::Raise {

bool Install() {
    g_enabled = g_isLocked && g_backup && g_unlock && g_lock && g_restore && g_select && g_getWielder && g_equipSite &&
                g_eventSite;
    if (!g_enabled) {
        FCSE::ApiPointer()->Log("raise: off, the inventory's or the watch strategy's calls were not found");
        return false;
    }
    const FCSE_PluginAPI* api = FCSE::ApiPointer();
    g_enabled = api->Hook(reinterpret_cast<void*>(g_equipSite.address()), reinterpret_cast<void*>(&OnEquip),
                          reinterpret_cast<void**>(&g_equip)) &&
                api->Hook(reinterpret_cast<void*>(g_eventSite.address()), reinterpret_cast<void*>(&OnEvent),
                          reinterpret_cast<void**>(&g_event));
    return g_enabled;
}

void Forget() { Clear(); }

uint32_t Filter(uint32_t signal) {
    if (signal == kUseGadget && g_ours) {
        g_confirm = true;
        return kTaken;
    }
    if (signal == kQuickSave && g_ours) {
        return kTaken;
    }
    // At a bed the watch view's Esc ends the dial, as in the stock game.
    if (signal == kPauseMenu && g_strategy != nullptr && !g_ours) {
        return kSkipSleep;
    }
    return signal;
}

bool TakeConfirm() { return g_confirm.exchange(false); }

bool Up() { return g_strategy != nullptr; }

bool Ours() { return g_ours; }

bool DialOpen() {
    uint8_t* strategy = g_strategy;
    return strategy != nullptr && Field<int32_t>(strategy, kStrategyControlMode) == 1;
}

float DialAngle() { return Field<float>(g_strategy.load(), kStrategyDialAngle); }

float DialOffset() { return Field<float>(g_strategy.load(), kStrategyDialOffset); }

void SetDialWanted(bool wanted) { g_wantDial = wanted; }

void Lower() {
    if (g_ours && g_strategy != nullptr) {
        g_lowerIn = std::max(g_lowerIn, 0.0f);
    }
}

void Tick(float seconds, bool pressed, uint8_t* pawn) {
    if (!g_enabled) {
        return;
    }
    if (pawn == nullptr) {
        Clear();
        return;
    }
    uint8_t* strategy = g_strategy;
    if (strategy != nullptr) {
        if (pressed || Blocked(pawn)) {
            Lower();
        }
        uint8_t* gadget = Field<uint8_t*>(strategy, kStrategyGadget);
        if (gadget == nullptr || g_getWielder(gadget) == nullptr) {
            // Puts back the held item only when our own lowering ended the raise.
            if (g_lowerIn < 0.0f) {
                g_backedUp = false;
            }
            if (g_ours) {
                PutBack(pawn);
            }
            Clear();
            return;
        }
        Hide(gadget);
    } else if (g_pending && (g_wait -= seconds) <= 0.0f) {
        PutBack(pawn);
        Clear();
    }

    if (g_ours && g_strategy != nullptr) {
        // While lowering, sends skip_sleep every kLowerWait seconds.
        if (g_lowerIn >= 0.0f) {
            g_lowerIn = std::max(g_lowerIn - seconds, 0.0f);
            if (g_lowerIn == 0.0f) {
                Player::Signal(pawn, kSkipSleep);
                g_lowerIn = kLowerWait;
            }
        }
    } else if (pressed && !g_pending && g_strategy == nullptr && Allowed(pawn)) {
        Start(pawn);
    }
}

}
