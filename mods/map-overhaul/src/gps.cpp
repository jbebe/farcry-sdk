#include "gps.h"

#include "engine.h"
#include "fcse_api.h"

#include <cstddef>
#include <cstdint>

namespace MapOverhaul::Gps {

namespace {
    using Engine::Field;
    // CVehicle::SVehicleImpl::AttachToSeat(seat, entry, pawn), which for the player binds his vehicle GPS
    // to the dashboard and shows it.
    using AttachToSeatFn = void(__fastcall*)(void* vehicle, void* unused, void* seat, uint32_t entry, uint8_t* pawn);

    FCSE::Relocation<AttachToSeatFn> g_attachSite{FCSE::Pattern(
        "55 8B EC 83 E4 F0 83 EC 54 53 56 8B F1 8B 4E 10 33 C0 85 C9 57 89 74 24 10 76 18 8B 56 0C 8B FF 8B "
        "7D 08 3B D7")};
    AttachToSeatFn g_attach = nullptr;

    // CPawn::GetInventoryView is the pawn's +0x10 plus 0x4F0; its implementation holds the vehicle GPS.
    constexpr ptrdiff_t kPawnParts = 0x10;
    constexpr ptrdiff_t kPartsInventoryView = 0x4F0;
    constexpr ptrdiff_t kViewImplementation = 0x04;
    constexpr ptrdiff_t kImplementationVehicleGps = 0x54;

    void __fastcall OnAttachToSeat(void* vehicle, void* unused, void* seat, uint32_t entry, uint8_t* pawn) {
        g_attach(vehicle, unused, seat, entry, pawn);
        uint8_t* view = Field<uint8_t*>(pawn, kPawnParts) + kPartsInventoryView;
        if (uint8_t* entity = Engine::EntityOf(Field<uint8_t*>(Field<uint8_t*>(view, kViewImplementation),
                                                               kImplementationVehicleGps))) {
            Engine::SetVisible(entity, false);
        }
    }
}

bool Install() {
    const bool dashboard = Engine::Found() && g_attachSite &&
                           FCSE::ApiPointer()->Hook(reinterpret_cast<void*>(g_attachSite.address()),
                                                    reinterpret_cast<void*>(&OnAttachToSeat),
                                                    reinterpret_cast<void**>(&g_attach));
    FCSE::Logf("GPS: %s on the dashboard", dashboard ? "none" : "still");
    return dashboard;
}

}
