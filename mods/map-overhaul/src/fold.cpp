#include "fold.h"

#include "compass.h"
#include "engine.h"
#include "fcse_api.h"
#include "seat.h"
#include "sheet.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <utility>

namespace MapOverhaul::Fold {

namespace {
    using Engine::Field;
    using SetEnumFn = void(__fastcall*)(uint8_t* animation, void* unused, uint32_t index, int32_t value);
    using CurrentVehicleFn = void*(__cdecl*)(uint8_t* pawn);
    using SignalFn = void(__fastcall*)(uint8_t* driver, void* unused, uint32_t signal);
    using StateDriverFn = uint8_t*(__fastcall*)(uint8_t* pawn);
    using ToggleGadgetFn = void(__fastcall*)(void* action, void* unused, uint8_t* pawn);
    using SetMapTypeFn = void(__fastcall*)(uint8_t* strategy, void* unused, int32_t type);

    // CAnimationComponent::SetEnum, by which the map's strategy gives the arms the monocular's set and back;
    // CVehicle::GetCurrentVehicle, the vehicle a pawn sits in; CGOStateMachineDriver::Signal, a signal to the
    // state machine CPawn::GetStateDriver gives, its vtable's +0x78; and CGOStateEventInventory::ToggleGadget,
    // the map key's action, which reads nothing of its own.
    FCSE::Relocation<SetEnumFn> g_setEnum{FCSE::Uplay(0x0051F4A0)};
    FCSE::Relocation<CurrentVehicleFn> g_currentVehicle{FCSE::Uplay(0x000E7330)};
    FCSE::Relocation<SignalFn> g_signal{FCSE::Uplay(0x0029DA10)};
    FCSE::Relocation<ToggleGadgetFn> g_toggleGadget{FCSE::Uplay(0x00CE2440)};
    // CGadgetMapStrategy::SetMapType, the game's change of the map's scale, which tells the player "toggle_areamap"
    // as it turns to the area map: what the opening mission's tutorial waits on before the story goes on.
    FCSE::Relocation<SetMapTypeFn> g_setMapType{FCSE::Uplay(0x006F0610)};
    constexpr int32_t kWorldMap = 0;
    constexpr int32_t kAreaMap = 1;
    constexpr size_t kStateDriverSlot = 0x78 / sizeof(void*);
    // The signal the map key's toggle puts the map away by in a vehicle, which on foot puts it away too, where
    // the toggle would take the gun out; and how long R waits on each step before it gives up.
    constexpr uint32_t kHolster = FCSE::Crc32("holsterweapon_now");
    constexpr float kGiveUp = 3.0f;
    // Seconds R's swap in a vehicle takes each way, down to the thigh and up again.
    constexpr float kSwap = 0.3f;

    // The arm sets, open and folded, and the two enums a gadget's arm set is given by. In a vehicle the arms
    // keep the map's own set, whose vehicle banks hold the folded sheet.
    constexpr int32_t kOpenSet = 9;
    constexpr int32_t kFoldedSet = 45;
    constexpr uint32_t kArmSets[] = {0x11, 0x12};
    constexpr uint32_t kAnimationComponent = FCSE::Crc32("CAnimationComponent");
    constexpr uint32_t kGraphicComponent = FCSE::Crc32("CGraphicComponent");
    // The strategy's equipment; the equipment's handles of its entity and of the pawn carrying it, and the arm
    // set CInventoryViewPawn::UpdateEquipAnim gives the arms as it comes out and HolsterMonocular gives them
    // back, iAnimationValue; the pawn's handle of its own; and an entity's frame in the world, 4x4 rows ending
    // in its place.
    constexpr ptrdiff_t kStrategyEquipment = 0x38;
    constexpr ptrdiff_t kEquipmentEntity = 0x08;
    constexpr ptrdiff_t kEquipmentOwner = 0x14;
    constexpr ptrdiff_t kEquipmentArmSet = 0x20;
    constexpr uint32_t kPawn = FCSE::Crc32("CPawn");
    constexpr ptrdiff_t kPawnEntity = 0x08;
    constexpr ptrdiff_t kEntityFrame = 0x30;
    // The sheet's root and Format bones: a bank keys Format's offset along the root's x past kLowered to carry
    // the sheet lowered, along its y how far a vehicle's has it out of its stowed place beside the thigh, and
    // along its z past kSeated to say it is a vehicle's, which a bank only blending in yet says too; how far
    // behind one another the stacked panels lie, in metres; and the scale the panels are hidden at.
    constexpr uint32_t kRoot = FCSE::Crc32("Map");
    constexpr uint32_t kFormat = FCSE::Crc32("Format");
    constexpr float kLowered = 0.5f;
    constexpr float kSeated = 0.001f;
    constexpr float kGap = 0.0025f;
    constexpr float kHidden = 1e-4f;
    // How the sheets behind the top one lie, by their place behind it: shifted across and up, metres, and turned
    // about their middle, radians; a badly folded map, the same each time it is folded. preview_hold.py's MESS.
    struct Lie {
        float x, y, turn;
    };
    constexpr Lie kMess[8] = {
        {0.002f, -0.001f, 0.004f},  {0.009f, -0.004f, 0.0436f}, {-0.002f, 0.002f, -0.006f},
        {0.001f, 0.003f, 0.008f},   {-0.006f, 0.011f, -0.0524f}, {0.003f, -0.002f, 0.005f},
        {0.004f, 0.008f, 0.0262f},  {-0.002f, -0.003f, -0.007f},
    };
    // The bends a folded map shows at its edges, sheet.py's BENDS: each on the bottom edge or the top of the
    // sheet at its place in the stack, 0 the shown one, looping round to the next behind it.
    struct Bend {
        uint32_t name;
        uint32_t place;
        float edge;
    };
    constexpr Bend kBends[] = {
        {FCSE::Crc32("BendB1"), 0, -1.0f},
        {FCSE::Crc32("BendT1"), 1, 1.0f},
        {FCSE::Crc32("BendB2"), 2, -1.0f},
        {FCSE::Crc32("BendT2"), 3, 1.0f},
    };

    // The format and the panel shown folded, R waiting to be acted on, and the last poses' verdicts.
    std::atomic<bool> g_folded{true};
    std::atomic<uint32_t> g_shown{4};
    std::atomic<bool> g_toggle{false};
    std::atomic<bool> g_stacked{false};
    std::atomic<bool> g_lowered{false};
    std::atomic<bool> g_vehicle{false};
    std::atomic<bool> g_mapOut{false};
    std::atomic<float> g_taken{0.0f};
    // In a vehicle, whether the right hand holds the compass in place of the map, and how far out of the stowed
    // place beside the thigh R's swap leaves what it holds, 0 to 1.
    std::atomic<bool> g_compass{false};
    std::atomic<float> g_swap{1.0f};
    // The map's skeleton and its bones, and the body's, each set on the game thread once its bones are found.
    std::atomic<uint8_t*> g_skeleton{nullptr};
    int g_root = -1;
    int g_format = -1;
    std::array<int, 9> g_panels = {};
    std::array<int, std::size(kBends)> g_bends = {};
    std::atomic<uint8_t*> g_body{nullptr};
    // On the game thread: whether the map was out last frame; while R puts it away to take it out in the other
    // format, that format, the pawn, and how long the step under way has taken; and whether R's swap in a vehicle
    // has the hand on its way down.
    bool g_out = false;
    bool g_switching = false;
    bool g_next = false;
    uint8_t* g_pawn = nullptr;
    float g_waited = 0.0f;
    bool g_swapping = false;

    uint8_t* MapSkeleton(uint8_t* strategy) {
        uint8_t* map = Engine::EntityOf(Field<uint8_t*>(Field<uint8_t*>(strategy, kStrategyEquipment), kEquipmentEntity));
        uint8_t* graphic = map != nullptr ? Engine::ComponentOf(map, kGraphicComponent) : nullptr;
        return graphic != nullptr ? Engine::SkeletonOf(graphic) : nullptr;
    }

    bool FindBones(uint8_t* skeleton) {
        g_root = Engine::FindBone(skeleton, kRoot);
        g_format = Engine::FindBone(skeleton, kFormat);
        for (size_t i = 0; i < g_panels.size(); ++i) {
            g_panels[i] = Engine::FindBone(skeleton, Sheet::kPanels[i]);
        }
        for (size_t i = 0; i < g_bends.size(); ++i) {
            g_bends[i] = Engine::FindBone(skeleton, kBends[i].name);
        }
        const auto missing = [](int b) { return b < 0; };
        return g_root >= 0 && g_format >= 0 && std::none_of(g_panels.begin(), g_panels.end(), missing) &&
               std::none_of(g_bends.begin(), g_bends.end(), missing);
    }

    const float* FrameOf(uint8_t* pawn) {
        uint8_t* entity = Engine::EntityOf(Field<uint8_t*>(pawn, kPawnEntity));
        return entity != nullptr ? &Field<float>(entity, kEntityFrame) : nullptr;
    }

    uint32_t PanelUnder(uint8_t* pawn) {
        const float* frame = FrameOf(pawn);
        return frame != nullptr ? Sheet::SpotOf(frame + 12).Panel() : g_shown.load();
    }

    int32_t ArmSet(bool folded, bool vehicle) {
        return folded && !vehicle ? kFoldedSet : kOpenSet;
    }

    void GiveArmSet(uint8_t* pawn, int32_t set) {
        uint8_t* entity = Engine::EntityOf(Field<uint8_t*>(pawn, kPawnEntity));
        uint8_t* animation = entity != nullptr ? Engine::ComponentOf(entity, kAnimationComponent) : nullptr;
        if (animation == nullptr) {
            return;
        }
        for (uint32_t index : kArmSets) {
            g_setEnum(animation, nullptr, index, set);
        }
    }

    void Signal(uint8_t* pawn, uint32_t signal) {
        uint8_t* driver = Field<StateDriverFn*>(pawn, 0)[kStateDriverSlot](pawn);
        if (driver != nullptr) {
            g_signal(driver, nullptr, signal);
        }
    }
}

bool Install() {
    const bool found = g_setEnum && g_currentVehicle && g_signal && g_toggleGadget && g_setMapType && Engine::Found();
    FCSE::Logf("fold: %s", found ? "the map comes out folded to the panel the player is in, R takes it out full"
                                  : "off, the arm sets' switch was not found");
    return found;
}

void Update(uint8_t* strategy, uint8_t* pawn, bool monocular, float seconds) {
    g_waited += seconds;
    uint8_t* equipment = Field<uint8_t*>(strategy, kStrategyEquipment);
    int32_t& armSet = Field<int32_t>(equipment, kEquipmentArmSet);
    if (pawn == nullptr) {
        g_out = false;
        g_mapOut = false;
        g_toggle = false;
        Seat::Ride(nullptr, seconds);
        // The game gives the arms the map's set as it comes out: the one for the format it will come out in, so
        // its take-out plays from the start; folded but for R's change, and the map's own in a vehicle.
        uint8_t* entity = Engine::EntityOf(Field<uint8_t*>(equipment, kEquipmentOwner));
        uint8_t* owner = entity != nullptr ? Engine::ComponentOf(entity, kPawn) : nullptr;
        const bool seated = owner != nullptr && g_currentVehicle(owner) != nullptr;
        if (owner != nullptr) {
            armSet = ArmSet(!g_switching || g_next, seated);
        }
        // The compass the plugin put in the hand is hidden with the map, and given back to the game out of the
        // vehicle, to the pawn holding it now, none when the game is unloading it.
        Compass::Put(strategy);
        if (!seated) {
            Compass::Release(strategy, owner);
        }
        Compass::Update(strategy, false, 0.0f, seconds);
        // Put away for R: taken out again at once, as the map key takes it out.
        if (g_switching && std::exchange(g_pawn, nullptr) != nullptr && owner != nullptr) {
            g_toggleGadget(nullptr, nullptr, owner);
            g_waited = 0.0f;
        }
        g_switching = g_switching && g_waited < kGiveUp;
        // In a vehicle the right hand keeps to the stowed sheet until it comes out again.
        g_vehicle = g_vehicle && g_switching;
        return;
    }
    uint8_t* skeleton = MapSkeleton(strategy);
    if (skeleton != g_skeleton) {
        g_skeleton = nullptr;
        if (skeleton != nullptr && FindBones(skeleton)) {
            g_skeleton = skeleton;
        }
    }
    uint8_t* body = Engine::BodySkeleton(pawn);
    if (body != g_body) {
        g_body = nullptr;
        if (body != nullptr && Seat::Find(body)) {
            g_body = body;
        }
    }
    const bool vehicle = g_currentVehicle(pawn) != nullptr;
    if (!g_out) {
        g_out = true;
        g_mapOut = true;
        g_folded = !g_switching || g_next;
        // In a vehicle the map comes out first.
        g_compass = false;
        g_swap = 1.0f;
        g_swapping = false;
        g_switching = false;
        g_shown = PanelUnder(pawn);
    }
    if (!vehicle) {
        Compass::Release(strategy, pawn);
    }
    g_vehicle = vehicle;
    const float* seat = FrameOf(pawn);
    Seat::Ride(vehicle ? seat : nullptr, seconds);
    const bool toggled = g_toggle.exchange(false);
    // A vehicle has the folded sheet only.
    g_folded = g_folded || vehicle;
    // R changes the map's scale for the game too, on to the area map, as its own flip would.
    if (toggled && !monocular) {
        g_setMapType(strategy, nullptr, kWorldMap);
        g_setMapType(strategy, nullptr, kAreaMap);
    }
    if (toggled && !monocular && vehicle) {
        // R in a vehicle has the right hand take the compass in place of the map or back: down to the stowed place
        // beside the thigh and up again with the other, by the plugin alone, so it answers at once.
        g_swapping = true;
    } else if (toggled && !monocular && !g_switching) {
        // R puts the map away and takes it out again, as the map key would twice, in the other format, folded
        // again to where the player is.
        g_switching = true;
        g_next = !g_folded;
        g_pawn = pawn;
        g_waited = 0.0f;
        Signal(pawn, kHolster);
    } else if (g_switching && g_pawn != nullptr && g_waited > kGiveUp) {
        g_switching = false;
        g_pawn = nullptr;
    }
    const float step = seconds / kSwap, swap = g_swap;
    if (g_swapping && swap <= step) {
        g_swapping = false;
        g_swap = 0.0f;
        g_compass = !g_compass;
        g_shown = PanelUnder(pawn);
        if (g_compass) {
            Compass::Take(strategy, pawn);
        } else {
            Compass::Put(strategy);
        }
    } else {
        g_swap = std::clamp(swap + (g_swapping ? -step : step), 0.0f, 1.0f);
    }
    // Open, the panel to fold to follows the player, for R and for the run.
    if (!g_folded) {
        g_shown = PanelUnder(pawn);
    }
    // The game gives the set back too as the monocular goes down.
    armSet = ArmSet(g_folded, vehicle);
    if (!monocular) {
        GiveArmSet(pawn, armSet);
    }
    // The compass shows on foot wherever the map is stacked, folded or carried lowered, and in a vehicle while the
    // right hand holds it; its needle turns with the player's heading, the seat's ahead axis from north.
    const float heading = seat != nullptr ? std::atan2(seat[4], seat[5]) : 0.0f;
    Compass::Update(strategy, vehicle ? g_compass.load() : g_stacked.load(), heading, seconds);
}

bool Toggle() {
    if (!g_mapOut) {
        return false;
    }
    g_toggle = true;
    return true;
}

bool InVehicle() {
    return g_vehicle;
}

bool Reading() {
    return g_mapOut && g_folded && !g_vehicle && !g_lowered;
}

void Pose(uint8_t* skeleton) {
    uint8_t* body = g_body;
    if (skeleton == nullptr) {
        return;
    }
    if (skeleton == body) {
        if (g_vehicle) {
            Seat::Hold(body, g_taken * g_swap, g_compass);
        }
        return;
    }
    if (skeleton != g_skeleton) {
        return;
    }
    const float* root = Engine::Model(skeleton, g_root);
    const float* format = Engine::Model(skeleton, g_format);
    float carried = 0.0f, taken = 0.0f, seat = 0.0f;
    for (int k = 0; k < 3; ++k) {
        const float offset = format[12 + k] - root[12 + k];
        carried += offset * root[k];
        taken += offset * root[4 + k];
        seat += offset * root[8 + k];
    }
    g_taken = std::clamp(taken, 0.0f, 1.0f);
    // A vehicle's bank seats the sheet from its first frame, before the update has seen the pawn seated.
    const bool seated = g_vehicle || seat > kSeated;
    const bool stacked = g_folded || seated || carried > kLowered;
    g_stacked = stacked;
    g_lowered = carried > kLowered;
    if (!stacked) {
        // Open, the bends are hidden at the root.
        for (int bone : g_bends) {
            float* model = Engine::Model(skeleton, bone);
            for (int k = 0; k < 16; ++k) {
                model[k] = k < 12 ? root[k] * kHidden : root[k];
            }
        }
        return;
    }
    // In a vehicle the sheet is held over the knee, wherever the bank had the map, and hidden until the body is
    // known and while the right hand holds the compass in its place.
    float inView[16];
    float scale = 1.0f;
    if (seated && body != nullptr) {
        float sheet[16];
        Seat::Sheet(body, g_taken * g_swap, sheet);
        Seat::InView(body, sheet, inView);
        root = inView;
    }
    if (seated && (body == nullptr || g_compass)) {
        scale = kHidden;
    }
    // Each panel's middle on the root's, the shown one squared at the front and the rest behind it in turn, each
    // lying as kMess has its place; each place's axes and middle kept for the bends.
    struct Place {
        float across[3], up[3], middle[3];
    };
    std::array<Place, 9> places = {};
    const uint32_t shown = g_shown;
    const float half = Sheet::kPanel / 2.0f;
    uint32_t behind = 0;
    for (uint32_t i = 0; i < g_panels.size(); ++i) {
        float* model = Engine::Model(skeleton, g_panels[i]);
        const float x = static_cast<float>(static_cast<int>(i % 3) - 1) * half;
        const float y = static_cast<float>(static_cast<int>(i / 3) - 1) * half;
        const Lie lie = i == shown ? Lie{} : kMess[behind++];
        Place& place = places[i == shown ? 0 : behind];
        const float z = -kGap * static_cast<float>(i == shown ? 0 : behind);
        const float c = std::cos(lie.turn), s = std::sin(lie.turn);
        for (int k = 0; k < 3; ++k) {
            place.across[k] = c * root[k] + s * root[4 + k];
            place.up[k] = c * root[4 + k] - s * root[k];
            place.middle[k] = root[12 + k] + lie.x * root[k] + lie.y * root[4 + k] + z * root[8 + k];
            model[k] = place.across[k] * scale;
            model[4 + k] = place.up[k] * scale;
            model[8 + k] = root[8 + k] * scale;
            model[12 + k] = place.middle[k] - x * place.across[k] - y * place.up[k];
        }
        model[3] = model[7] = model[11] = 0.0f;
    }
    // Each bend on its sheet's edge, turned half round for the top one so it loops out past it either way.
    for (size_t j = 0; j < g_bends.size(); ++j) {
        const Place& place = places[kBends[j].place];
        const float edge = kBends[j].edge;
        float* model = Engine::Model(skeleton, g_bends[j]);
        for (int k = 0; k < 3; ++k) {
            model[k] = -edge * place.across[k] * scale;
            model[4 + k] = -edge * place.up[k] * scale;
            model[8 + k] = root[8 + k] * scale;
            model[12 + k] = place.middle[k] + edge * half * place.up[k];
        }
        model[3] = model[7] = model[11] = 0.0f;
    }
}

bool Hidden(uint32_t panel) {
    return g_stacked && (panel != g_shown || g_compass);
}

}
