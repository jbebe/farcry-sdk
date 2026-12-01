#include "paper.h"

#include "engine.h"
#include "fcse_api.h"

#include <cstdint>
#include <cstdio>

namespace MapOverhaul::Paper {

namespace {
    using Engine::Field;

    // A counted hold on a texture resource as the engine passes one by value: the resource, its count at +4, and
    // whether the hold has it locked.
    struct Texture {
        uint8_t* resource;
        bool locked;
    };
    using UpdateMapTextureFn = void(__fastcall*)(uint8_t* strategy, void* unused, void* pawn, int sector);
    using SetMapTextureFn = void(__fastcall*)(uint8_t* strategy, void* unused, Texture texture);
    using PathIdFn = uint32_t*(__fastcall*)(uint32_t* id, void* unused, const char* path);
    using GetTextureFn = Texture*(__fastcall*)(void* manager, void* unused, Texture* out, const uint32_t* id);
    using IsLoadedFn = bool(__fastcall*)(uint8_t* resource);
    using DestroyFn = void(__fastcall*)(uint8_t* resource, void* unused, int free);

    // CGadgetMapStrategy::UpdateMapTexture(pawn, sector), the map's texture picked by its type; SetMapTexture, which
    // puts a texture on the map's own copy of its MAPTOP material and lets go of the hold it is given; CPathID's
    // constructor from a path; and CResourceManager::GetResource<CTextureResource>.
    FCSE::Relocation<UpdateMapTextureFn> g_updateSite{FCSE::Uplay(0x006F0040)};
    UpdateMapTextureFn g_update = nullptr;
    FCSE::Relocation<SetMapTextureFn> g_setMapTexture{FCSE::Uplay(0x006EDE80)};
    FCSE::Relocation<PathIdFn> g_pathId{FCSE::Uplay(0x00233C20)};
    FCSE::Relocation<GetTextureFn> g_getTexture{FCSE::Uplay(0x00086880)};
    // UpdateMapTexture's own load by path, whose first instruction reads the resource manager's instance.
    FCSE::Relocation<uint8_t*> g_managerRead{FCSE::Pattern(
        "8B 35 ?? ?? ?? ?? 50 8D 8C 24 84 00 00 00 E8 ?? ?? ?? ?? 50 8D 4C 24 20 51 8B CE E8")};
    constexpr ptrdiff_t kManagerAddress = 2;
    // A resource's count and its vtable's IsLoaded, as UpdateMapTexture asks before it puts a texture on.
    constexpr ptrdiff_t kResourceCount = 0x04;
    constexpr size_t kIsLoadedSlot = 0x18 / sizeof(void*);

    // Each world's sheet, named after the world, a material of the sheet's model each so all stay loaded; a world
    // with none, or whose name is not found, has world 1's.
    constexpr const char* kPaper = "graphics\\objects\\mapcompass\\sheet\\%s.xbt";
    constexpr const char* kFirstWorld = "world1";

    void Release(Texture texture) {
        if (texture.resource != nullptr && --Field<int32_t>(texture.resource, kResourceCount) == 0) {
            Field<DestroyFn*>(texture.resource, 0)[0](texture.resource, nullptr, 1);
        }
    }

    // A hold on the world's paper, or none where it is not loaded.
    Texture Paper(const char* world) {
        char path[96];
        std::snprintf(path, sizeof(path), kPaper, world);
        uint32_t id = 0;
        g_pathId(&id, nullptr, path);
        void* manager = **reinterpret_cast<void***>(g_managerRead.get() + kManagerAddress);
        Texture paper{};
        g_getTexture(manager, nullptr, &paper, &id);
        if (paper.resource != nullptr && Field<IsLoadedFn*>(paper.resource, 0)[kIsLoadedSlot](paper.resource)) {
            return paper;
        }
        Release(paper);
        return {};
    }

    void __fastcall OnUpdateMapTexture(uint8_t* strategy, void* unused, void* pawn, int sector) {
        const char* world = Engine::WorldName();
        Texture paper = world != nullptr ? Paper(world) : Texture{};
        if (paper.resource == nullptr) {
            paper = Paper(kFirstWorld);
        }
        if (paper.resource != nullptr) {
            g_setMapTexture(strategy, nullptr, paper);
        }
    }
}

bool Install() {
    const bool found = g_updateSite && g_setMapTexture && g_pathId && g_getTexture && g_managerRead;
    const bool hooked = found && FCSE::ApiPointer()->Hook(reinterpret_cast<void*>(g_updateSite.address()),
                                                          reinterpret_cast<void*>(&OnUpdateMapTexture),
                                                          reinterpret_cast<void**>(&g_update));
    FCSE::Logf("paper: %s", !hooked                     ? "off, the map's texture update was not found"
                            : Engine::WorldNameFound() ? "the map shows the loaded world's sheet"
                                                       : "world 1's sheet in every world, the world's name was not found");
    return hooked;
}

}
