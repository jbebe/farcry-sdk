#include "posts.h"

#include "engine/entity.h"
#include "engine/game.h"
#include "engine/hud.h"
#include "engine/marker.h"
#include "fcse_api.h"
#include "report.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <span>
#include <string>
#include <vector>

namespace {
    using namespace OutpostOverhaul;

    // A post's map marker, where it stands, and its supply: 0 ammo, 1 health, 2 explosives, 3 fuel.
    struct Post {
        uint64_t marker;
        float x, y;
        uint8_t kind;
    };

    struct Guard {
        uint64_t soldier;
        uint16_t post;
    };

#include "posts_table.inc"

    struct World {
        const char* name;
        std::span<const Post> posts;
        // Sorted by soldier.
        std::span<const Guard> guards;
    };

    const World kWorlds[] = {
        {"world1", kWorld1Posts, kWorld1Guards},
        {"world2", kWorld2Posts, kWorld2Guards},
        {"testrange", kTestRangePosts, kTestRangeGuards},
    };

    constexpr const char* kFriendlyKey = "OutpostOverhaul.Friendly";
    constexpr const char* kLastNearKey = "OutpostOverhaul.LastNear";

    // On the player, before a world's name: that world's posts on his side.
    constexpr const char* kHeldKey = "OutpostOverhaul.Held.";
    // The most text such a list takes.
    constexpr size_t kHeldText = 512;
    // The string table's section of the taken post's messages, and their key before the count.
    constexpr const char* kMessageSection = "PGPs";
    constexpr const char* kMessageKey = "OutpostHeld_";
    // The highest count there is a message for: every guard post of both worlds.
    constexpr int kAllPosts = 57;

    constexpr float kNear = 50.0f;
    constexpr double kMovedDays = 0.01;
    constexpr auto kPoll = std::chrono::seconds(1);
    // Polls in a row near a post before it is taken: time for its guards to spawn around a player put down there.
    constexpr int kArrivedPolls = 3;

    // By side, hostile first: the post's icon, then its supply's, by kind.
    constexpr const char* kPostIcons[] = {"gadgets.ObjectiveIcons.GuardPost_Hostile",
                                          "gadgets.ObjectiveIcons.GuardPost_Locked"};
    constexpr const char* kSupplyIcons[][4] = {
        {"gadgets.ObjectiveIcons.AmmoPile_Hostile", "gadgets.ObjectiveIcons.Health_Hostile",
         "gadgets.ObjectiveIcons.ExplosivePile_Hostile", "gadgets.ObjectiveIcons.FuelPile_Hostile"},
        {"gadgets.ObjectiveIcons.AmmoPile", "gadgets.ObjectiveIcons.Health",
         "gadgets.ObjectiveIcons.ExplosivePile", "gadgets.ObjectiveIcons.FuelPile"},
    };

    struct Member {
        uint64_t soldier;
        void* holder;
    };

    // How a garrison stands to the player: hostile from its spawn, on his side, or on it until he killed one.
    enum class Stand { kHostile, kSpared, kBetrayed };

    // What happened to the garrison the engine spawned last; a respawn starts it over.
    struct Garrison {
        std::vector<Member> live;
        Stand stand = Stand::kHostile;
        // A member died.
        bool fought = false;
        // The polls in a row with the player near.
        int nearPolls = 0;
    };

    const World* g_world = nullptr;
    std::vector<Garrison> g_garrisons;
    int g_sparedGarrisons = 0;
    int g_resetDays = 7;
    std::chrono::steady_clock::time_point g_lastPoll;

    const FCSE_EntityDataAPI& Data() { return *FCSE::ApiPointer()->EntityData; }

    void SetStand(Garrison& garrison, Stand stand) {
        g_sparedGarrisons += (stand == Stand::kSpared) - (garrison.stand == Stand::kSpared);
        garrison.stand = stand;
    }

    void Reset(Garrison& garrison) {
        for (Member& member : garrison.live) {
            Entity::Release(member.holder);
        }
        g_sparedGarrisons -= garrison.stand == Stand::kSpared;
        garrison = {};
    }

    // The loaded world's table, or null; a new world drops what was known of the last one.
    const World* CurrentWorld() {
        const char* name = Game::WorldName();
        const World* world = nullptr;
        for (const World& candidate : kWorlds) {
            if (name != nullptr && std::strcmp(name, candidate.name) == 0) {
                world = &candidate;
            }
        }
        if (world != g_world) {
            for (Garrison& garrison : g_garrisons) {
                Reset(garrison);
            }
            g_world = world;
            g_garrisons.assign(world != nullptr ? world->posts.size() : 0, Garrison{});
        }
        return world;
    }

    const Guard* GuardOf(uint64_t soldier) {
        if (g_world == nullptr) {
            return nullptr;
        }
        const auto guards = g_world->guards;
        const auto it = std::lower_bound(guards.begin(), guards.end(), soldier,
                                         [](const Guard& guard, uint64_t id) { return guard.soldier < id; });
        return it != guards.end() && it->soldier == soldier ? &*it : nullptr;
    }

    // The garrison the table puts the soldier in, or null.
    Garrison* GarrisonOf(uint64_t soldier) {
        const Guard* guard = GuardOf(soldier);
        return guard != nullptr ? &g_garrisons[guard->post] : nullptr;
    }

    // The soldier's place among the garrison's living, or their end.
    std::vector<Member>::iterator Living(Garrison& garrison, uint64_t soldier) {
        return std::find_if(garrison.live.begin(), garrison.live.end(),
                            [soldier](const Member& member) { return member.soldier == soldier; });
    }

    bool IsFriendly(void* marker) {
        int32_t friendly = 0;
        return Data().GetInt(marker, kFriendlyKey, &friendly) && friendly == 1;
    }

    // Runs `apply` on the post's marker entity, if it is loaded.
    template <class Fn>
    void WithMarker(const Post& post, Fn apply) {
        void* holder = Entity::Acquire(post.marker);
        if (void* marker = Entity::Of(holder)) {
            apply(marker);
        }
        Entity::Release(holder);
    }

    // Drops the dead and those the engine took out of the world alive.
    void Poll(const Post& post, Garrison& garrison) {
        for (auto it = garrison.live.begin(); it != garrison.live.end();) {
            void* soldier = Entity::Of(it->holder);
            if (soldier == nullptr || Entity::Health(soldier).value_or(1.0f) <= 0.0f) {
                if (soldier == nullptr) {
                    Report("outpost %llu guard %llu left the world", post.marker, it->soldier);
                } else {
                    garrison.fought = true;
                }
                Entity::Release(it->holder);
                it = garrison.live.erase(it);
            } else {
                ++it;
            }
        }
    }

    // A post after its update: whether it is on the player's side, the day he was last near it, and
    // whether this update took it.
    struct State {
        bool friendly;
        float lastNear;
        bool taken;
    };

    State Update(const Post& post, Garrison& garrison, void* marker, double days, bool near) {
        bool friendly = IsFriendly(marker);
        float lastNear = 0.0f;
        Data().GetFloat(marker, kLastNearKey, &lastNear);
        const bool empty = garrison.live.empty();
        bool taken = false;
        garrison.nearPolls = near ? garrison.nearPolls + 1 : 0;

        // No member of a garrison that spawned hostile and lost a man is alive in the world.
        if (!friendly && garrison.nearPolls >= kArrivedPolls && garrison.stand == Stand::kHostile && garrison.fought &&
            empty) {
            Data().SetInt(marker, kFriendlyKey, 1);
            friendly = taken = true;
        } else if (friendly && !near && days - lastNear >= g_resetDays && empty) {
            Data().SetInt(marker, kFriendlyKey, 0);
            Reset(garrison);
            friendly = false;
            Report("outpost %llu reverted", post.marker);
        }
        if (friendly && near && (taken || std::abs(days - lastNear) > kMovedDays)) {
            lastNear = static_cast<float>(days);
            Data().SetFloat(marker, kLastNearKey, lastNear);
        }

        if (!Marker::MapOverhaulLoaded()) {
            Marker::SetIcon(marker, 0, kPostIcons[friendly]);
            if (post.kind < std::size(kSupplyIcons[0])) {
                Marker::SetIcon(marker, 1, kSupplyIcons[friendly][post.kind]);
            }
        }
        return {friendly, lastNear, taken};
    }

    std::string HeldKey(const World& world) { return std::string(kHeldKey) + world.name; }

    // Leaves on the player, who is saved and goes to the other world, the day he was last near each of
    // this world's posts on his side, in hundredths of a day.
    void Keep(void* player, const std::vector<float>& held) {
        std::string text;
        for (float lastNear : held) {
            text += (text.empty() ? "" : ",") + std::to_string(std::lround(lastNear * 100.0f));
        }
        const std::string key = HeldKey(*g_world);
        char kept[kHeldText] = "";
        Data().GetString(player, key.c_str(), kept, sizeof(kept));
        if (text != kept) {
            Data().SetString(player, key.c_str(), text.c_str());
        }
    }

    // The posts of the other worlds still on the player's side on day `days`, by what Keep left of them.
    int HeldElsewhere(void* player, double days) {
        int held = 0;
        for (const World& world : kWorlds) {
            char text[kHeldText];
            if (&world == g_world || !Data().GetString(player, HeldKey(world).c_str(), text, sizeof(text))) {
                continue;
            }
            for (char* entry = text; *entry != '\0';) {
                char* end = nullptr;
                const double lastNear = std::strtol(entry, &end, 10) / 100.0;
                if (end == entry) {
                    break;
                }
                held += days - lastNear < g_resetDays;
                entry = *end == ',' ? end + 1 : end;
            }
        }
        return held;
    }
}

namespace OutpostOverhaul::Posts {

void SetResetDays(int days) { g_resetDays = days; }

std::optional<bool> Spawning(uint64_t soldier) {
    CurrentWorld();
    const Guard* guard = GuardOf(soldier);
    if (guard == nullptr) {
        return std::nullopt;
    }
    bool friendly = false;
    WithMarker(g_world->posts[guard->post], [&](void* marker) { friendly = IsFriendly(marker); });
    return friendly;
}

void Spawned(uint64_t soldier, void* holder, bool friendly) {
    const Guard* guard = GuardOf(soldier);
    if (guard == nullptr) {
        return;
    }
    Garrison& garrison = g_garrisons[guard->post];
    Poll(g_world->posts[guard->post], garrison);
    if (garrison.live.empty()) {
        Reset(garrison);
        SetStand(garrison, friendly ? Stand::kSpared : Stand::kHostile);
    }
    if (Living(garrison, soldier) == garrison.live.end()) {
        Entity::AddRef(holder);
        garrison.live.push_back({soldier, holder});
    }
    Report("outpost %llu guard %llu spawned %s", g_world->posts[guard->post].marker, soldier,
           friendly ? "friendly" : "hostile");
}

void Killed(uint64_t soldier, bool byPlayer) {
    Garrison* garrison = GarrisonOf(soldier);
    if (garrison == nullptr) {
        return;
    }
    const auto place = Living(*garrison, soldier);
    if (place == garrison->live.end()) {
        return;
    }
    Entity::Release(place->holder);
    garrison->live.erase(place);
    garrison->fought = true;

    if (byPlayer && garrison->stand == Stand::kSpared) {
        const Post& post = g_world->posts[garrison - g_garrisons.data()];
        SetStand(*garrison, Stand::kBetrayed);
        WithMarker(post, [](void* marker) { Data().SetInt(marker, kFriendlyKey, 0); });
        Report("outpost %llu betrayed", post.marker);
    }
}

bool IsGuard(uint64_t soldier) {
    Garrison* garrison = GarrisonOf(soldier);
    return garrison != nullptr && Living(*garrison, soldier) != garrison->live.end();
}

bool IsSpared(uint64_t soldier) {
    Garrison* garrison = GarrisonOf(soldier);
    return garrison != nullptr && garrison->stand == Stand::kSpared &&
           Living(*garrison, soldier) != garrison->live.end();
}

bool AnySpared() { return g_sparedGarrisons != 0; }

void Tick() {
    const auto now = std::chrono::steady_clock::now();
    if (now - g_lastPoll < kPoll) {
        return;
    }
    g_lastPoll = now;

    void* player = Game::PlayerEntity();
    double days = 0.0;
    if (player == nullptr || Game::Loading() || CurrentWorld() == nullptr || !Game::Days(days)) {
        return;
    }
    float x = 0.0f;
    float y = 0.0f;
    Entity::Position(player, x, y);

    std::vector<float> held;
    held.reserve(g_world->posts.size());
    std::vector<uint64_t> taken;
    size_t seen = 0;
    for (size_t i = 0; i < g_world->posts.size(); ++i) {
        const Post& post = g_world->posts[i];
        Garrison& garrison = g_garrisons[i];
        Poll(post, garrison);
        const bool near = std::hypot(x - post.x, y - post.y) <= kNear;
        WithMarker(post, [&](void* marker) {
            const State state = Update(post, garrison, marker, days, near);
            ++seen;
            if (state.friendly) {
                held.push_back(state.lastNear);
            }
            if (state.taken) {
                taken.push_back(post.marker);
            }
        });
    }
    // A world not all of whose markers are loaded says nothing of what is held in it.
    if (seen == g_world->posts.size()) {
        Keep(player, held);
    }
    if (taken.empty()) {
        return;
    }
    const int all = static_cast<int>(held.size()) + HeldElsewhere(player, days);
    for (uint64_t marker : taken) {
        Report("outpost %llu taken, %d on the player's side, %zu of %zu markers seen", marker, all, seen,
               g_world->posts.size());
    }
    Hud::Message(kMessageSection, (kMessageKey + std::to_string(std::min(all, kAllPosts))).c_str());
}

}
