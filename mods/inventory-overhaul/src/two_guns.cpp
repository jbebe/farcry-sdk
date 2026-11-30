// Each gun keeps its slot on it as entity data. The engine keeps its classes: only the number keys,
// the wheel, the gun count and what a pickup replaces change, on the HUD too.
#include "two_guns.h"

#include "engine/game_thread.h"
#include "engine/inventory.h"
#include "engine/memory.h"
#include "fcse_api.h"
#include "items.h"
#include "test_window.h"

#include <algorithm>
#include <utility>
#include <vector>

namespace InventoryOverhaul::TwoGuns {

namespace {
    using ActionFn = void(__fastcall*)(void* node, void* unused, void* context, void* extra);
    using AddWeaponFn = void(__fastcall*)(void* inventory, void* unused, void* weapon);
    using SelectWeaponFn = bool(__fastcall*)(void* inventory, void* unused, const uint32_t* category);
    using FindByClassFn = void*(__fastcall*)(void* inventory, void* unused, const uint32_t* category);
    using PrePickupFn = void(__fastcall*)(void* pickup, void* unused, void* pawn);
    using PickFn = bool(__fastcall*)(void* pickup, void* unused, void* user, uint32_t flag);
    using EquippedFn = void*(__fastcall*)(void* view, void* unused);
    using StepFn = bool(__fastcall*)(void* inventory, void* unused);
    using GizmoIconsFn = void(__fastcall*)(void* hud, void* unused, const int32_t* interaction);
    using GizmoUpdateFn = void(__fastcall*)(void* hud, void* unused, float frameTime);
    using AimedAtFn = int32_t*(__fastcall*)(void* hud, void* unused, int32_t* interaction, uint32_t low,
                                            uint32_t high);
    using CheckPickableFn = bool(__fastcall*)(void* pickup, void* unused, void* user);
    using IsJammedFn = bool(__fastcall*)(void* weapon, void* unused);

    // CInventoryViewPawn::GetEquippedWeapon, which the HUD asks for the player every frame; a state
    // machine node's action; the inventory's AddWeapon(CWeapon*), SelectWeapon(class),
    // GetWeaponFromCategory(class) and the wheel's SelectNextWeapon and SelectPreviousWeapon;
    // CPickupWeapon's PrePickup(pawn) and Pick(user, flag).
    FCSE::Relocation<EquippedFn> g_equippedSite{FCSE::Uplay(0x00127DA0)};
    FCSE::Relocation<ActionFn> g_actionSite{FCSE::Uplay(0x00CE27F0)};
    FCSE::Relocation<AddWeaponFn> g_addWeaponSite{FCSE::Uplay(0x001285F0)};
    FCSE::Relocation<SelectWeaponFn> g_selectWeaponSite{FCSE::Uplay(0x0012D670)};
    FCSE::Relocation<FindByClassFn> g_findByClassSite{FCSE::Uplay(0x00128FB0)};
    FCSE::Relocation<StepFn> g_nextSite{FCSE::Uplay(0x0012AB50)};
    FCSE::Relocation<StepFn> g_previousSite{FCSE::Uplay(0x0012AD00)};
    FCSE::Relocation<PrePickupFn> g_prePickupSite{FCSE::Uplay(0x00099450)};
    FCSE::Relocation<PickFn> g_pickSite{FCSE::Uplay(0x00099E90)};
    // CFCXMainHudUI's switch gizmo, the icons of what is aimed at and of what it replaces:
    // SelectSwitchGizmoIcons(interaction), UpdateSwitchGizmo(frame time), and the interaction with what
    // is aimed at, made from its handle.
    FCSE::Relocation<GizmoIconsFn> g_gizmoIconsSite{FCSE::Uplay(0x00807580)};
    FCSE::Relocation<GizmoUpdateFn> g_gizmoUpdateSite{FCSE::Uplay(0x008094D0)};
    FCSE::Relocation<AimedAtFn> g_aimedAt{FCSE::Uplay(0x008092E0)};
    // CPickupWeapon::CheckPickable(user), given the user's handle by value, which it releases; its
    // base refuses a user whose gun in hand CWeapon::IsJammed says is jammed.
    FCSE::Relocation<CheckPickableFn> g_checkPickableSite{
        FCSE::Pattern("83 B9 14 01 00 00 00 53 56 8B 74 24 0C 74 1D 83 46 08 FF 75 10 8B CE E8 ?? ?? ?? ?? "
                      "56 E8 ?? ?? ?? ?? 83 C4 04 32 C0 5E 5B C2 04 00 51 8B C4 89 30")};
    FCSE::Relocation<IsJammedFn> g_isJammedSite{FCSE::Uplay(0x0012E940)};
    ActionFn g_action = nullptr;
    AddWeaponFn g_addWeapon = nullptr;
    SelectWeaponFn g_selectWeapon = nullptr;
    FindByClassFn g_findByClass = nullptr;
    StepFn g_next = nullptr;
    StepFn g_previous = nullptr;
    PrePickupFn g_prePickup = nullptr;
    PickFn g_pick = nullptr;
    EquippedFn g_equipped = nullptr;
    GizmoIconsFn g_gizmoIcons = nullptr;
    GizmoUpdateFn g_gizmoUpdate = nullptr;
    CheckPickableFn g_checkPickable = nullptr;
    IsJammedFn g_isJammed = nullptr;

    constexpr int kSlots = 2;
    constexpr const char* kSlotKey = "InventoryOverhaul.Slot";
    // The node's action. Number keys 3, 2 and 4 run the actions that select the primary, secondary
    // and special class.
    constexpr ptrdiff_t kActionType = 0x10;
    constexpr uint32_t kSelectPrimary = 0x0A;
    constexpr uint32_t kSelectSecondary = 0x0B;
    constexpr uint32_t kSelectSpecial = 0x0C;
    constexpr uint32_t kTwinSalt = FCSE::Crc32("InventoryOverhaul.Twin");
    // An interaction's words, the first its type, 1 for a gun on the ground; the gizmo's state, 2
    // while it shows, and the handle of what is aimed at.
    constexpr size_t kInteractionWords = 0x10;
    constexpr int32_t kGunOnGround = 1;
    constexpr ptrdiff_t kGizmoState = 0xB8;
    constexpr uint32_t kGizmoShown = 2;
    constexpr ptrdiff_t kGizmoTarget = 0x98;

    // The slot the number key being handled asks for, 0 for none; -1 outside a number key.
    int g_keySlot = -1;
    // Set while anything picks a weapon up.
    bool g_inPickup = false;
    // Set while a gun on the ground asks whether it may be picked up.
    bool g_askingPickable = false;
    // Set when a weapon is added some other way, as a save's are, until the player's guns are seen.
    bool g_check = true;
    // How many Quiet holds are alive; none sets g_check.
    int g_quiet = 0;
    // The gun the player's pickup added, and the inventory it went into.
    struct Picked {
        void* inventory;
        void* weapon;
    };
    Picked g_picked{};
    // Set while the gizmo's icons are chosen for a gun on the ground; that HUD, and the carried gun
    // it was shown replacing.
    bool g_inGizmo = false;
    void* g_gizmoHud = nullptr;
    void* g_gizmoReplaced = nullptr;
}

void SetSlot(void* weapon, int slot) {
    FCSE::ApiPointer()->EntityData->SetInt(Inventory::Entity(weapon), kSlotKey, slot);
}

int SlotOf(void* weapon) {
    int32_t slot = 0;
    return FCSE::ApiPointer()->EntityData->GetInt(Inventory::Entity(weapon), kSlotKey, &slot) ? slot
                                                                                              : 0;
}

const Inventory::Weapon* InSlot(const std::vector<Inventory::Weapon>& guns, int slot) {
    for (const Inventory::Weapon& gun : guns) {
        if (SlotOf(gun.weapon) == slot) {
            return &gun;
        }
    }
    return nullptr;
}

const Inventory::Weapon* InHand(const void* inventory, const std::vector<Inventory::Weapon>& guns) {
    for (const Inventory::Weapon& gun : guns) {
        if (Inventory::IsInHand(inventory, gun.item)) {
            return &gun;
        }
    }
    return nullptr;
}

// The engine draws the first gun of the class asked for, so `gun` then takes its place, which
// matters when both guns are of one class. With nothing in hand a switch brings nothing up, so the
// gun is drawn at once, as a pickup draws it. Nothing is drawn while the inventory is locked.
bool Draw(void* inventory, const Inventory::Weapon& gun) {
    if (Inventory::Locked(inventory)) {
        return false;
    }
    if (Inventory::HandEmpty(inventory)) {
        Inventory::SelectAtOnce(inventory, gun);
    } else if (!g_selectWeapon(inventory, nullptr, Inventory::Category(gun.weapon))) {
        return false;
    }
    Inventory::Equip(inventory, Inventory::Id(gun.item));
    return true;
}

namespace {
    // The slot whose key the gun's class had in the game: the primary's 3 is gun 1, the
    // secondary's 2 gun 2. The special class's 4 reaches nothing now.
    int GameSlot(void* weapon) {
        return Inventory::Is(weapon, Inventory::kPrimary) ? 1
               : Inventory::Is(weapon, Inventory::kSecondary) ? 2
                                                              : 0;
    }

    // Two guns of the same model share an item id, which would make the engine draw the first
    // whichever is asked for; the later one gets an id of its own.
    void SeparateTwins(const std::vector<Inventory::Weapon>& guns) {
        for (auto gun = guns.begin(); gun != guns.end(); ++gun) {
            uint32_t& id = Inventory::Id(gun->item);
            while (std::any_of(guns.begin(), gun, [&](const Inventory::Weapon& earlier) {
                return Inventory::Id(earlier.item) == id;
            })) {
                id += kTwinSalt;
            }
        }
    }

    // Gives every gun an item id and a slot of its own. Slots already held are kept; a gun without
    // one, as every gun is in a save from before the mod, takes its class's slot from the game if
    // free, else the free one. With `drop`, a gun left over is dropped, and true is returned if it was
    // in hand.
    bool PlaceGuns(void* inventory, bool drop) {
        const std::vector<Inventory::Weapon> guns = Inventory::Guns(inventory);
        SeparateTwins(guns);
        bool taken[kSlots + 1] = {};
        std::vector<const Inventory::Weapon*> unplaced;
        for (const Inventory::Weapon& gun : guns) {
            const int slot = SlotOf(gun.weapon);
            if (slot >= 1 && slot <= kSlots && !taken[slot]) {
                taken[slot] = true;
            } else {
                unplaced.push_back(&gun);
            }
        }
        std::stable_partition(unplaced.begin(), unplaced.end(), [](const Inventory::Weapon* gun) {
            return GameSlot(gun->weapon) != 0;
        });
        bool droppedInHand = false;
        for (const Inventory::Weapon* gun : unplaced) {
            int slot = GameSlot(gun->weapon);
            if (slot == 0 || taken[slot]) {
                slot = static_cast<int>(std::find(taken + 1, taken + kSlots + 1, false) - taken);
            }
            if (slot <= kSlots) {
                taken[slot] = true;
                SetSlot(gun->weapon, slot);
                FCSE::Logf("the %s is gun %d", Inventory::Name(gun->weapon), slot);
            } else if (drop) {
                FCSE::Logf("the %s is a third gun: dropped", Inventory::Name(gun->weapon));
                droppedInHand |= Inventory::IsInHand(inventory, gun->item);
                Inventory::Drop(inventory, gun->weapon);
            } else {
                SetSlot(gun->weapon, 0);
                FCSE::Logf("the %s is a third gun", Inventory::Name(gun->weapon));
            }
        }
        return droppedInHand;
    }

    // Whether a new gun has to take a carried gun's place: two in the slots, or as many guns in all as
    // Items allows.
    bool Full(const void* inventory, const std::vector<Inventory::Weapon>& guns) {
        return guns.size() >= kSlots || Items::Full(inventory);
    }

    // The carried gun a new one takes the place of: none while there is room or no gun is carried,
    // else the one in hand, else gun 1, else the first of `guns`.
    const Inventory::Weapon* ToReplace(const void* inventory, const std::vector<Inventory::Weapon>& guns) {
        if (guns.empty() || !Full(inventory, guns)) {
            return nullptr;
        }
        if (const Inventory::Weapon* gun = InHand(inventory, guns)) {
            return gun;
        }
        const Inventory::Weapon* first = InSlot(guns, 1);
        return first != nullptr ? first : &guns.front();
    }

    // The carried gun the player's next pickup would replace, or null.
    void* Replaced(const void* inventory) {
        const std::vector<Inventory::Weapon> guns = Inventory::Guns(inventory);
        const Inventory::Weapon* gun = ToReplace(inventory, guns);
        return gun != nullptr ? gun->weapon : nullptr;
    }

    // Draws gun 1, else gun 2.
    void DrawFirst(void* inventory) {
        const std::vector<Inventory::Weapon> guns = Inventory::Guns(inventory);
        const Inventory::Weapon* gun = InSlot(guns, 1);
        if (gun == nullptr) {
            gun = InSlot(guns, 2);
        }
        if (gun != nullptr) {
            Draw(inventory, *gun);
        }
    }

    // Places the player's guns and drops a third; gun 1 is drawn if the dropped one was in hand.
    void Tidy(void* inventory) {
        if (PlaceGuns(inventory, true)) {
            DrawFirst(inventory);
        }
    }

    // A save's guns are added before the save's own data on them comes back, which replaces any
    // slot given then; they are placed here, the first time the HUD asks for the player's gun. The
    // test window's buttons are carried out here too.
    void* __fastcall OnEquipped(void* view, void* unused) {
        static bool running = false;
        if ((g_check || TestWindow::Pending()) && !g_inPickup && !running &&
            GameThread::IsCurrent()) {
            void* inventory = Inventory::OfView(view);
            if (Inventory::IsPlayers(inventory)) {
                running = true;
                if (std::exchange(g_check, false)) {
                    Tidy(inventory);
                }
                TestWindow::Run(inventory);
                running = false;
            }
        }
        return g_equipped(view, unused);
    }

    void __fastcall OnAction(void* node, void* unused, void* context, void* extra) {
        const auto action = Read<uint32_t>(node, kActionType);
        g_keySlot = action == kSelectPrimary ? 1
                    : action == kSelectSecondary ? 2
                    : action == kSelectSpecial ? 0
                                               : -1;
        g_action(node, unused, context, extra);
        g_keySlot = -1;
    }

    // Key 3 draws gun 1 and key 2 gun 2, whatever their class; key 4 draws nothing.
    bool __fastcall OnSelectWeapon(void* inventory, void* unused, const uint32_t* category) {
        const int slot = g_keySlot;
        if (slot < 0 || !Inventory::IsPlayers(inventory)) {
            return g_selectWeapon(inventory, unused, category);
        }
        if (slot == 0) {
            return false;
        }
        std::vector<Inventory::Weapon> guns = Inventory::Guns(inventory);
        const Inventory::Weapon* gun = InSlot(guns, slot);
        if (gun == nullptr && !guns.empty()) {
            Tidy(inventory);
            guns = Inventory::Guns(inventory);
            gun = InSlot(guns, slot);
        }
        if (gun == nullptr || (Inventory::IsInHand(inventory, gun->item) && Inventory::Drawn(inventory))) {
            return false;
        }
        if (!Draw(inventory, *gun)) {
            return false;
        }
        FCSE::Logf("key: gun %d, the %s", slot, Inventory::Name(gun->weapon));
        return true;
    }

    // The wheel steps `step`, 1 or -1, through the machete, gun 1 and gun 2, whatever their class, and
    // from nothing to the first or the last.
    bool Step(void* inventory, int step) {
        const std::vector<Inventory::Weapon> weapons = Inventory::Weapons(inventory);
        std::vector<const Inventory::Weapon*> order;
        for (const Inventory::Weapon& weapon : weapons) {
            if (!Inventory::IsGun(weapon.weapon)) {
                order.push_back(&weapon);
            }
        }
        for (int slot = 1; slot <= kSlots; ++slot) {
            if (const Inventory::Weapon* gun = InSlot(weapons, slot)) {
                order.push_back(gun);
            }
        }
        if (order.empty()) {
            return false;
        }
        const uint32_t current = Inventory::Current(inventory);
        const auto at = std::find_if(order.begin(), order.end(), [&](const Inventory::Weapon* weapon) {
            return Inventory::Id(weapon->item) == current;
        });
        if (at == order.end()) {
            return Draw(inventory, *(step > 0 ? order.front() : order.back()));
        }
        const int count = static_cast<int>(order.size());
        const int from = static_cast<int>(at - order.begin());
        const int to = (from + step + count) % count;
        return to != from && Draw(inventory, *order[to]);
    }

    bool __fastcall OnNext(void* inventory, void* unused) {
        return Inventory::IsPlayers(inventory) ? Step(inventory, 1) : g_next(inventory, unused);
    }

    bool __fastcall OnPrevious(void* inventory, void* unused) {
        return Inventory::IsPlayers(inventory) ? Step(inventory, -1) : g_previous(inventory, unused);
    }

    // A gun the player picks up goes into gun 1 when both slots are empty and into the empty one when
    // one is. Full, it takes the place of the gun in hand, else of gun 1, which falls at their feet;
    // with none carried it falls there itself. A weapon added any other way is placed the next time
    // the HUD asks for the player's gun.
    void __fastcall OnAddWeapon(void* inventory, void* unused, void* weapon) {
        if (!g_inPickup || !Inventory::IsPlayers(inventory) || !Inventory::IsGun(weapon)) {
            g_check |= !g_inPickup && g_quiet == 0;
            return g_addWeapon(inventory, unused, weapon);
        }
        const std::vector<Inventory::Weapon> carried = Inventory::Guns(inventory);
        const bool full = Full(inventory, carried);
        int slot = InSlot(carried, 1) == nullptr ? 1 : 2;
        if (const Inventory::Weapon* out = ToReplace(inventory, carried)) {
            slot = SlotOf(out->weapon);
            FCSE::Logf("the %s takes gun %d: the %s is dropped", Inventory::Name(weapon), slot,
                       Inventory::Name(out->weapon));
            Inventory::Drop(inventory, out->weapon);
        }
        g_addWeapon(inventory, unused, weapon);
        if (full && carried.empty()) {
            FCSE::Logf("the %s would be a gun too many: dropped", Inventory::Name(weapon));
            Inventory::Drop(inventory, weapon);
            return;
        }
        SetSlot(weapon, slot);
        PlaceGuns(inventory, false);
        g_picked = {inventory, weapon};
    }

    // A pickup replaces the carried gun of its class, which the player's no longer is: AddWeapon
    // makes room instead, and the gizmo shows the gun it will drop.
    void* __fastcall OnFindByClass(void* inventory, void* unused, const uint32_t* category) {
        if (g_inGizmo && Inventory::IsPlayers(inventory)) {
            return g_gizmoReplaced;
        }
        if (g_inPickup && Inventory::IsPlayers(inventory)) {
            return nullptr;
        }
        return g_findByClass(inventory, unused, category);
    }

    void __fastcall OnGizmoIcons(void* hud, void* unused, const int32_t* interaction) {
        g_gizmoHud = nullptr;
        g_gizmoReplaced = nullptr;
        const void* inventory = Inventory::PlayerInventory();
        if (interaction[0] == kGunOnGround && inventory != nullptr) {
            g_inGizmo = true;
            g_gizmoHud = hud;
            g_gizmoReplaced = Replaced(inventory);
        }
        g_gizmoIcons(hud, unused, interaction);
        g_inGizmo = false;
    }

    // The gizmo chooses its icons only when what is aimed at changes; while it shows a gun on the
    // ground they are chosen again when the gun it replaces changes, as when the other gun is drawn.
    void __fastcall OnGizmoUpdate(void* hud, void* unused, float frameTime) {
        g_gizmoUpdate(hud, unused, frameTime);
        if (hud != g_gizmoHud || Read<uint32_t>(hud, kGizmoState) != kGizmoShown) {
            return;
        }
        const void* inventory = Inventory::PlayerInventory();
        if (inventory == nullptr || Replaced(inventory) == g_gizmoReplaced) {
            return;
        }
        int32_t interaction[kInteractionWords];
        g_aimedAt(hud, nullptr, interaction, Read<uint32_t>(hud, kGizmoTarget),
                  Read<uint32_t>(hud, kGizmoTarget + sizeof(uint32_t)));
        OnGizmoIcons(hud, nullptr, interaction);
    }

    // A gun on the ground can be picked up with a jammed gun in hand, which it replaces.
    bool __fastcall OnCheckPickable(void* pickup, void* unused, void* user) {
        g_askingPickable = true;
        const bool pickable = g_checkPickable(pickup, unused, user);
        g_askingPickable = false;
        return pickable;
    }

    bool __fastcall OnIsJammed(void* weapon, void* unused) {
        return !g_askingPickable && g_isJammed(weapon, unused);
    }

    void __fastcall OnPrePickup(void* pickup, void* unused, void* pawn) {
        g_inPickup = true;
        g_prePickup(pickup, unused, pawn);
        g_inPickup = false;
    }

    // The gun the pickup added is drawn, as the game draws a gun picked up.
    bool __fastcall OnPick(void* pickup, void* unused, void* user, uint32_t flag) {
        g_inPickup = true;
        const bool picked = g_pick(pickup, unused, user, flag);
        g_inPickup = false;
        const Picked added = std::exchange(g_picked, {});
        if (added.weapon == nullptr) {
            return picked;
        }
        for (const Inventory::Weapon& gun : Inventory::Guns(added.inventory)) {
            if (gun.weapon == added.weapon && !Inventory::IsInHand(added.inventory, gun.item)) {
                Inventory::SelectAtOnce(added.inventory, gun);
            }
        }
        return picked;
    }
}

void Settle(void* inventory) { PlaceGuns(inventory, false); }

Quiet::Quiet() { ++g_quiet; }

Quiet::~Quiet() { --g_quiet; }

void Release(void* inventory, const Inventory::Weapon& gun, bool drop) {
    const bool inHand = Inventory::IsInHand(inventory, gun.item);
    if (drop) {
        FCSE::Logf("dropped gun %d, the %s", SlotOf(gun.weapon), Inventory::Name(gun.weapon));
        Inventory::Drop(inventory, gun.weapon);
    } else {
        Inventory::Remove(inventory, gun.weapon);
    }
    if (inHand) {
        DrawFirst(inventory);
    }
}

bool Install() {
    if (!Inventory::Install() || !GameThread::Install()) {
        FCSE::ApiPointer()->Log("an inventory address is missing on this build: two guns is off");
        return false;
    }
    const bool added = Hook(g_addWeaponSite, &OnAddWeapon, &g_addWeapon) &&
                       Hook(g_equippedSite, &OnEquipped, &g_equipped);
    const bool keys = Hook(g_selectWeaponSite, &OnSelectWeapon, &g_selectWeapon) &&
                      Hook(g_actionSite, &OnAction, &g_action);
    const bool wheel = Hook(g_nextSite, &OnNext, &g_next) && Hook(g_previousSite, &OnPrevious, &g_previous);
    const bool pickups = Hook(g_findByClassSite, &OnFindByClass, &g_findByClass) &&
                         Hook(g_prePickupSite, &OnPrePickup, &g_prePickup) &&
                         Hook(g_pickSite, &OnPick, &g_pick);
    const bool gizmo = pickups && g_aimedAt && Hook(g_gizmoIconsSite, &OnGizmoIcons, &g_gizmoIcons) &&
                       Hook(g_gizmoUpdateSite, &OnGizmoUpdate, &g_gizmoUpdate);
    const bool jammed = Hook(g_checkPickableSite, &OnCheckPickable, &g_checkPickable) &&
                        Hook(g_isJammedSite, &OnIsJammed, &g_isJammed);
    FCSE::Logf("two guns: adding %s, keys %s, wheel %s, pickups %s, their HUD %s, with a jammed gun %s",
               added ? "on" : "off", keys ? "on" : "off", wheel ? "on" : "off", pickups ? "on" : "off",
               gizmo ? "on" : "off", jammed ? "on" : "off");
    return added || keys || wheel || pickups;
}

}
