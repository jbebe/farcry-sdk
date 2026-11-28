#include "markers.h"

#include "engine.h"
#include "fcse_api.h"
#include "fold.h"
#include "sheet.h"

#include <cstddef>
#include <cstdint>
#include <unordered_map>

namespace MapOverhaul::Markers {

namespace {
    using Engine::Field;
    using ProcessFn = void(__fastcall*)(uint8_t* strategy, void* unused, uint8_t* marker, void* pawn, int sector,
                                        uint32_t* count);
    using PlaceFn = bool(__fastcall*)(uint8_t* strategy, void* unused, int sector, const float* from, const float* at,
                                      float* out, float* angle, bool* outside);
    using CategoryFn = const uint32_t*(__fastcall*)(void* equipment, void* unused);

    // CGadgetMapStrategy's ProcessMarker, which places one marker's icons on the map every frame the map is
    // out, and the WorldSpaceToGadgetMapSpace it asks where, which unspawns a marker's icons when it says no.
    FCSE::Relocation<uint8_t*> g_processSite{FCSE::Uplay(0x006F1640)};
    FCSE::Relocation<uint8_t*> g_placeSite{FCSE::Uplay(0x006ED0B0)};
    ProcessFn g_process = nullptr;
    PlaceFn g_place = nullptr;

    // The strategy's equipment and the equipment's category, the map's being "map"; the bone hash an icon
    // is hung on as it is spawned, the map's lower-left corner; and its markers' records, each the marker's
    // handle and then, at +8 and +0xC, the handles of its icon and of a second one some markers have.
    constexpr ptrdiff_t kStrategyEquipment = 0x38;
    constexpr size_t kCategorySlot = 0x8C / sizeof(void*);
    constexpr uint32_t kMap = FCSE::Crc32("map");
    constexpr ptrdiff_t kSpawnBone = 0xC0;
    constexpr ptrdiff_t kRecords = 0x14C;
    constexpr ptrdiff_t kRecordCount = 0x150;
    constexpr ptrdiff_t kRecordSize = 0x1C;
    constexpr ptrdiff_t kRecordIcons[] = {0x08, 0x0C};
    // A handle's entity; the equipment's handle of its own entity.
    constexpr ptrdiff_t kHandleEntity = 0x0C;
    constexpr ptrdiff_t kEquipmentEntity = 0x08;

    // How far the icons stand in front of the paper.
    constexpr float kLift = 0.002f;

    // On the game thread, while a marker of the map is placed: the strategy, and the panel the marker lies
    // on once asked; and each icon entity's panel, as last hung.
    uint8_t* g_strategy = nullptr;
    uint32_t g_panel = 0;
    std::unordered_map<uint8_t*, uint32_t> g_hung;

    bool IsMap(uint8_t* strategy) {
        void* equipment = Field<void*>(strategy, kStrategyEquipment);
        return equipment != nullptr && *Field<CategoryFn*>(equipment, 0)[kCategorySlot](equipment, nullptr) == kMap;
    }

    // The record of a marker, matched as the game matches it.
    uint8_t* RecordOf(uint8_t* strategy, const uint8_t* marker) {
        uint8_t* records = Field<uint8_t*>(strategy, kRecords);
        const uint32_t count = Field<uint32_t>(strategy, kRecordCount);
        for (uint32_t i = 0; i < count; ++i) {
            uint8_t* record = records + i * kRecordSize;
            const uint8_t* handle = Field<uint8_t*>(record, 0);
            if (Field<uint32_t>(handle, 0) == Field<uint32_t>(marker, 0) &&
                Field<uint32_t>(handle, 4) == Field<uint32_t>(marker, 4) &&
                Field<uint8_t*>(handle, kHandleEntity) == Field<uint8_t*>(marker, kHandleEntity)) {
                return record;
            }
        }
        return nullptr;
    }

    uint8_t* IconOf(uint8_t* record, ptrdiff_t slot) {
        return record != nullptr ? Engine::EntityOf(Field<uint8_t*>(record, slot)) : nullptr;
    }

    // Where a world position lies on the held sheet: its panel, and the spot in that panel's frame, whose
    // hinge lies on the panel's edge toward the middle, in front of the paper where it hangs back too.
    uint32_t Place(const float* at, float* out, bool* outside) {
        const Sheet::Spot spot = Sheet::SpotOf(at);
        const float fold = Sheet::kPanel / 2.0f;
        const uint32_t panel = spot.Panel();
        *outside = spot.outside;
        out[0] = spot.x - static_cast<float>(spot.column) * fold;
        out[1] = spot.y - static_cast<float>(spot.row) * fold;
        out[2] = kLift + (panel == Sheet::kHangingPanel ? Sheet::Hang(out[0], out[1]) : 0.0f);
        return panel;
    }

    uint32_t BoneOf(uint32_t panel) {
        return Sheet::kPanels[panel];
    }

    // Hangs an icon already spawned on another panel on its marker's; the strategy places it there next frame.
    void Rehang(uint8_t* strategy, uint8_t* record, ptrdiff_t slot, uint32_t panel) {
        uint8_t* handle = Field<uint8_t*>(record, slot);
        uint8_t* map = Engine::EntityOf(Field<uint8_t*>(Field<uint8_t*>(strategy, kStrategyEquipment), kEquipmentEntity));
        if (map == nullptr) {
            return;
        }
        Engine::Bind(map, handle, BoneOf(panel));
    }

    bool __fastcall OnPlace(uint8_t* strategy, void* unused, int sector, const float* from, const float* at, float* out,
                            float* angle, bool* outside) {
        if (strategy != g_strategy) {
            return g_place(strategy, unused, sector, from, at, out, angle, outside);
        }
        g_panel = Place(at, out, outside);
        if (Fold::Hidden(g_panel)) {
            return false;
        }
        *angle = 0.0f;
        // An icon spawned after this is hung on the marker's panel; ProcessMarker puts the corner back.
        Field<uint32_t>(strategy, kSpawnBone) = BoneOf(g_panel);
        return true;
    }

    void __fastcall OnProcess(uint8_t* strategy, void* unused, uint8_t* marker, void* pawn, int sector,
                              uint32_t* count) {
        if (!IsMap(strategy)) {
            return g_process(strategy, unused, marker, pawn, sector, count);
        }
        uint8_t* before = RecordOf(strategy, marker);
        uint8_t* was[] = {IconOf(before, kRecordIcons[0]), IconOf(before, kRecordIcons[1])};
        const uint32_t corner = Field<uint32_t>(strategy, kSpawnBone);
        g_strategy = strategy;
        g_panel = UINT32_MAX;
        g_process(strategy, unused, marker, pawn, sector, count);
        g_strategy = nullptr;
        Field<uint32_t>(strategy, kSpawnBone) = corner;
        if (g_panel == UINT32_MAX) {
            return;
        }
        uint8_t* record = RecordOf(strategy, marker);
        for (int k = 0; k < 2; ++k) {
            uint8_t* icon = IconOf(record, kRecordIcons[k]);
            if (icon == nullptr) {
                continue;
            }
            const auto hung = g_hung.find(icon);
            if (icon != was[k]) {
                g_hung[icon] = g_panel;
            } else if (hung == g_hung.end() || hung->second != g_panel) {
                Rehang(strategy, record, kRecordIcons[k], g_panel);
                g_hung[icon] = g_panel;
            }
        }
    }

    template <class Fn>
    bool Hook(uintptr_t site, Fn detour, Fn* original) {
        return site != 0 && FCSE::ApiPointer()->Hook(reinterpret_cast<void*>(site), reinterpret_cast<void*>(detour),
                                                     reinterpret_cast<void**>(original));
    }
}

bool Install() {
    const bool hooked = Engine::Found() && Hook(g_placeSite.address(), &OnPlace, &g_place) &&
                        Hook(g_processSite.address(), &OnProcess, &g_process);
    FCSE::Logf("markers: %s", hooked ? "the map's icons at their places on the whole sheet, hung on its panels"
                                     : "off, the map's marker placing was not found");
    return hooked;
}

}
