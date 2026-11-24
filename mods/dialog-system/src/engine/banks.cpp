// CBarkManagerService::FinalizeLoad reads SPBarkData.banklist into a std::set of bank numbers; see
// docs/docs/file-formats/bark-banks.md. Adding to that set is what lets a mod's bank load without
// shipping the whole list.
#include "engine/banks.h"

#include "fcse_api.h"

namespace {
    using FinalizeLoadFn = void(__fastcall*)(void* service, void* unused);
    // std::set<unsigned>::insert(pair<iterator, bool>* result, const unsigned* value).
    using InsertFn = void(__fastcall*)(void* set, void* unused, void* result, const uint32_t* value);

    FCSE::Relocation<FinalizeLoadFn> g_finalizeLoadSite{FCSE::Uplay(0x00138B00)};
    FCSE::Relocation<InsertFn> g_insert{FCSE::Uplay(0x00498670)};
    constexpr ptrdiff_t kBankSet = 0x48;

    FinalizeLoadFn g_originalFinalizeLoad = nullptr;
    void* g_service = nullptr;

    void __fastcall FinalizeLoadDetour(void* service, void* unused) {
        g_originalFinalizeLoad(service, unused);
        g_service = service;
    }
}

namespace DialogSystem::Banks {

bool Install() {
    if (!g_finalizeLoadSite || !g_insert) {
        FCSE::ApiPointer()->Log("banks: the bark manager's bank list was not found in this build");
        return false;
    }
    return FCSE::ApiPointer()->Hook(reinterpret_cast<void*>(g_finalizeLoadSite.address()),
                                    reinterpret_cast<void*>(&FinalizeLoadDetour),
                                    reinterpret_cast<void**>(&g_originalFinalizeLoad));
}

bool Add(uint32_t bank) {
    if (g_service == nullptr) {
        return false;
    }
    uint32_t result[2] = {};
    g_insert.get()(static_cast<uint8_t*>(g_service) + kBankSet, nullptr, result, &bank);
    return true;
}

}
